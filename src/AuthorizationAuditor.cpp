#include "AuthorizationAuditor.h"
#include <Poco/DateTimeFormatter.h>
#include <Poco/DateTimeFormat.h>
#include <Poco/DateTimeParser.h>

AuthorizationAuditor::AuthorizationAuditor(std::shared_ptr<DatabaseConnection> db,
                                         bool enabled,
                                         bool logGranted,
                                         bool asyncLogging)
    : _db(db), _enabled(enabled), _logGranted(logGranted), 
      _asyncLogging(asyncLogging), _shutdown(false) {
    
    // Start async logging thread if enabled
    if (_asyncLogging) {
        _logThread = std::thread(&AuthorizationAuditor::asyncLogWorker, this);
    }
}

AuthorizationAuditor::~AuthorizationAuditor() {
    // Signal shutdown and wait for thread to finish
    if (_asyncLogging && _logThread.joinable()) {
        _shutdown = true;
        _queueCondition.notify_one();
        _logThread.join();
    }
}

void AuthorizationAuditor::log(const AuthorizationContext& context, 
                               const AuthorizationDecision& decision) {
    // Check if logging is enabled
    if (!_enabled) {
        return;
    }
    
    // Check if we should log this decision based on configuration
    // If logGranted is false, only log denials
    if (!_logGranted && decision.granted) {
        return;
    }
    
    // Extract user information
    int userId = 0;
    std::string username;
    if (context.user) {
        userId = context.user->getId();
        username = context.user->getUsername();
    }
    
    // Extract resource information
    std::string resourceType = context.resourceType.value_or("");
    int resourceId = context.resourceId.value_or(0);
    
    // Format timestamp for database storage
    std::string timestamp = Poco::DateTimeFormatter::format(
        context.timestamp, 
        Poco::DateTimeFormat::ISO8601_FORMAT
    );
    
    // Create pending log entry
    PendingLogEntry entry;
    entry.userId = userId;
    entry.username = username;
    entry.permission = context.permission.getName();
    entry.resourceType = resourceType;
    entry.resourceId = resourceId;
    entry.granted = decision.granted;
    entry.reason = decision.reason;
    entry.ipAddress = context.ipAddress;
    entry.userAgent = context.userAgent;
    entry.timestamp = timestamp;
    
    if (_asyncLogging) {
        // Add to queue for async processing
        {
            std::lock_guard<std::mutex> lock(_queueMutex);
            _logQueue.push(entry);
        }
        _queueCondition.notify_one();
    } else {
        // Write synchronously
        writeLogEntry(entry);
    }
}

void AuthorizationAuditor::writeLogEntry(const PendingLogEntry& entry) {
    // Insert audit entry into database
    std::string sql = R"(
        INSERT INTO authorization_audit_log 
        (user_id, username, permission, resource_type, resource_id, 
         granted, reason, ip_address, user_agent, created_at)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
    )";
    
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(entry.userId);
    params.push_back(entry.username);
    params.push_back(entry.permission);
    params.push_back(entry.resourceType);
    params.push_back(entry.resourceId);
    params.push_back(entry.granted);
    params.push_back(entry.reason);
    params.push_back(entry.ipAddress);
    params.push_back(entry.userAgent);
    params.push_back(entry.timestamp);
    
    _db->execute(sql, params);
}

void AuthorizationAuditor::asyncLogWorker() {
    while (!_shutdown) {
        std::unique_lock<std::mutex> lock(_queueMutex);
        
        // Wait for entries in queue or shutdown signal
        _queueCondition.wait(lock, [this] {
            return !_logQueue.empty() || _shutdown;
        });
        
        // Process all pending entries
        while (!_logQueue.empty()) {
            PendingLogEntry entry = _logQueue.front();
            _logQueue.pop();
            
            // Unlock while writing to database to avoid blocking
            lock.unlock();
            
            try {
                writeLogEntry(entry);
            } catch (const std::exception& e) {
                // Log error but continue processing
                // In production, you might want to use a proper logger here
            }
            
            lock.lock();
        }
    }
    
    // Flush remaining entries on shutdown
    while (!_logQueue.empty()) {
        PendingLogEntry entry = _logQueue.front();
        _logQueue.pop();
        
        try {
            writeLogEntry(entry);
        } catch (const std::exception& e) {
            // Ignore errors during shutdown
        }
    }
}

std::vector<AuditEntry> AuthorizationAuditor::findByUser(int userId,
                                                         const Poco::DateTime& from,
                                                         const Poco::DateTime& to) {
    std::string sql = R"(
        SELECT id, user_id, username, permission, resource_type, resource_id,
               granted, reason, ip_address, user_agent, created_at
        FROM authorization_audit_log
        WHERE user_id = ? AND created_at >= ? AND created_at <= ?
        ORDER BY created_at DESC
    )";
    
    std::string fromStr = Poco::DateTimeFormatter::format(from, Poco::DateTimeFormat::ISO8601_FORMAT);
    std::string toStr = Poco::DateTimeFormatter::format(to, Poco::DateTimeFormat::ISO8601_FORMAT);
    
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(userId);
    params.push_back(fromStr);
    params.push_back(toStr);
    
    auto results = _db->query(sql, params);
    
    std::vector<AuditEntry> entries;
    for (const auto& row : results) {
        AuditEntry entry;
        entry.id = row.at("id").convert<int>();
        entry.userId = row.at("user_id").convert<int>();
        entry.username = row.at("username").convert<std::string>();
        entry.permission = row.at("permission").convert<std::string>();
        entry.resourceType = row.at("resource_type").convert<std::string>();
        entry.resourceId = row.at("resource_id").convert<int>();
        entry.granted = row.at("granted").convert<bool>();
        entry.reason = row.at("reason").convert<std::string>();
        entry.ipAddress = row.at("ip_address").convert<std::string>();
        entry.userAgent = row.at("user_agent").convert<std::string>();
        
        // Parse timestamp
        std::string timestampStr = row.at("created_at").convert<std::string>();
        int tzd;
        Poco::DateTimeParser::parse(Poco::DateTimeFormat::ISO8601_FORMAT, timestampStr, entry.timestamp, tzd);
        
        entries.push_back(entry);
    }
    
    return entries;
}

std::vector<AuditEntry> AuthorizationAuditor::findByPermission(const std::string& permission,
                                                               const Poco::DateTime& from,
                                                               const Poco::DateTime& to) {
    std::string sql = R"(
        SELECT id, user_id, username, permission, resource_type, resource_id,
               granted, reason, ip_address, user_agent, created_at
        FROM authorization_audit_log
        WHERE permission = ? AND created_at >= ? AND created_at <= ?
        ORDER BY created_at DESC
    )";
    
    std::string fromStr = Poco::DateTimeFormatter::format(from, Poco::DateTimeFormat::ISO8601_FORMAT);
    std::string toStr = Poco::DateTimeFormatter::format(to, Poco::DateTimeFormat::ISO8601_FORMAT);
    
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(permission);
    params.push_back(fromStr);
    params.push_back(toStr);
    
    auto results = _db->query(sql, params);
    
    std::vector<AuditEntry> entries;
    for (const auto& row : results) {
        AuditEntry entry;
        entry.id = row.at("id").convert<int>();
        entry.userId = row.at("user_id").convert<int>();
        entry.username = row.at("username").convert<std::string>();
        entry.permission = row.at("permission").convert<std::string>();
        entry.resourceType = row.at("resource_type").convert<std::string>();
        entry.resourceId = row.at("resource_id").convert<int>();
        entry.granted = row.at("granted").convert<bool>();
        entry.reason = row.at("reason").convert<std::string>();
        entry.ipAddress = row.at("ip_address").convert<std::string>();
        entry.userAgent = row.at("user_agent").convert<std::string>();
        
        // Parse timestamp
        std::string timestampStr = row.at("created_at").convert<std::string>();
        int tzd;
        Poco::DateTimeParser::parse(Poco::DateTimeFormat::ISO8601_FORMAT, timestampStr, entry.timestamp, tzd);
        
        entries.push_back(entry);
    }
    
    return entries;
}

std::vector<AuditEntry> AuthorizationAuditor::findDenials(const Poco::DateTime& from,
                                                          const Poco::DateTime& to) {
    std::string sql = R"(
        SELECT id, user_id, username, permission, resource_type, resource_id,
               granted, reason, ip_address, user_agent, created_at
        FROM authorization_audit_log
        WHERE granted = 0 AND created_at >= ? AND created_at <= ?
        ORDER BY created_at DESC
    )";
    
    std::string fromStr = Poco::DateTimeFormatter::format(from, Poco::DateTimeFormat::ISO8601_FORMAT);
    std::string toStr = Poco::DateTimeFormatter::format(to, Poco::DateTimeFormat::ISO8601_FORMAT);
    
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(fromStr);
    params.push_back(toStr);
    
    auto results = _db->query(sql, params);
    
    std::vector<AuditEntry> entries;
    for (const auto& row : results) {
        AuditEntry entry;
        entry.id = row.at("id").convert<int>();
        entry.userId = row.at("user_id").convert<int>();
        entry.username = row.at("username").convert<std::string>();
        entry.permission = row.at("permission").convert<std::string>();
        entry.resourceType = row.at("resource_type").convert<std::string>();
        entry.resourceId = row.at("resource_id").convert<int>();
        entry.granted = row.at("granted").convert<bool>();
        entry.reason = row.at("reason").convert<std::string>();
        entry.ipAddress = row.at("ip_address").convert<std::string>();
        entry.userAgent = row.at("user_agent").convert<std::string>();
        
        // Parse timestamp
        std::string timestampStr = row.at("created_at").convert<std::string>();
        int tzd;
        Poco::DateTimeParser::parse(Poco::DateTimeFormat::ISO8601_FORMAT, timestampStr, entry.timestamp, tzd);
        
        entries.push_back(entry);
    }
    
    return entries;
}

void AuthorizationAuditor::setEnabled(bool enabled) {
    _enabled = enabled;
}

void AuthorizationAuditor::setLogGranted(bool logGranted) {
    _logGranted = logGranted;
}

void AuthorizationAuditor::setAsyncLogging(bool asyncLogging) {
    if (_asyncLogging == asyncLogging) {
        return;
    }
    
    // Flush pending entries before changing mode
    flush();
    
    if (_asyncLogging && _logThread.joinable()) {
        // Stop async thread
        _shutdown = true;
        _queueCondition.notify_one();
        _logThread.join();
        _shutdown = false;
    }
    
    _asyncLogging = asyncLogging;
    
    if (_asyncLogging) {
        // Start async thread
        _logThread = std::thread(&AuthorizationAuditor::asyncLogWorker, this);
    }
}

void AuthorizationAuditor::flush() {
    if (!_asyncLogging) {
        return;
    }
    
    // Wait for queue to be empty
    std::unique_lock<std::mutex> lock(_queueMutex);
    while (!_logQueue.empty()) {
        lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        lock.lock();
    }
}

void AuthorizationAuditor::deleteOlderThan(const Poco::DateTime& cutoff) {
    std::string sql = "DELETE FROM authorization_audit_log WHERE created_at < ?";
    
    std::string cutoffStr = Poco::DateTimeFormatter::format(cutoff, Poco::DateTimeFormat::ISO8601_FORMAT);
    
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(cutoffStr);
    
    _db->execute(sql, params);
}
