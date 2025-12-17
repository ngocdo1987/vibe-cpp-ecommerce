#include "UserIdentity.h"
#include <Poco/JSON/Parser.h>
#include <Poco/JSON/Stringifier.h>
#include <Poco/DateTimeParser.h>
#include <Poco/DateTimeFormatter.h>
#include <Poco/DateTimeFormat.h>
#include <sstream>

UserIdentity::UserIdentity(int id, const std::string& username, const std::string& email)
    : _id(id)
    , _username(username)
    , _email(email)
    , _active(true)
    , _locked(false)
    , _disabled(false)
    , _lockedUntil()
{
}

int UserIdentity::getId() const {
    return _id;
}

std::string UserIdentity::getUsername() const {
    return _username;
}

std::string UserIdentity::getEmail() const {
    return _email;
}

bool UserIdentity::isActive() const {
    return _active;
}

bool UserIdentity::isLocked() const {
    return _locked;
}

bool UserIdentity::isDisabled() const {
    return _disabled;
}

void UserIdentity::setActive(bool active) {
    _active = active;
}

void UserIdentity::setLocked(bool locked) {
    _locked = locked;
}

void UserIdentity::setDisabled(bool disabled) {
    _disabled = disabled;
}

Poco::DateTime UserIdentity::getLockedUntil() const {
    return _lockedUntil;
}

void UserIdentity::setLockedUntil(const Poco::DateTime& until) {
    _lockedUntil = until;
}

std::string UserIdentity::serialize() const {
    Poco::JSON::Object jsonObj;
    
    jsonObj.set("id", _id);
    jsonObj.set("username", _username);
    jsonObj.set("email", _email);
    jsonObj.set("active", _active);
    jsonObj.set("locked", _locked);
    jsonObj.set("disabled", _disabled);
    
    // Serialize the lockedUntil timestamp as ISO 8601 string
    // Only include if it's not a default/empty DateTime
    if (_lockedUntil.year() > 0) {
        std::string lockedUntilStr = Poco::DateTimeFormatter::format(
            _lockedUntil, 
            Poco::DateTimeFormat::ISO8601_FORMAT
        );
        jsonObj.set("lockedUntil", lockedUntilStr);
    } else {
        jsonObj.set("lockedUntil", "");
    }
    
    std::ostringstream oss;
    Poco::JSON::Stringifier::stringify(jsonObj, oss);
    return oss.str();
}

UserIdentity UserIdentity::deserialize(const std::string& data) {
    Poco::JSON::Parser parser;
    Poco::Dynamic::Var result = parser.parse(data);
    Poco::JSON::Object::Ptr jsonObj = result.extract<Poco::JSON::Object::Ptr>();
    
    int id = jsonObj->getValue<int>("id");
    std::string username = jsonObj->getValue<std::string>("username");
    std::string email = jsonObj->getValue<std::string>("email");
    
    UserIdentity identity(id, username, email);
    
    identity.setActive(jsonObj->getValue<bool>("active"));
    identity.setLocked(jsonObj->getValue<bool>("locked"));
    identity.setDisabled(jsonObj->getValue<bool>("disabled"));
    
    // Deserialize the lockedUntil timestamp
    std::string lockedUntilStr = jsonObj->getValue<std::string>("lockedUntil");
    if (!lockedUntilStr.empty()) {
        int tzd;
        Poco::DateTime lockedUntil = Poco::DateTimeParser::parse(
            Poco::DateTimeFormat::ISO8601_FORMAT,
            lockedUntilStr,
            tzd
        );
        identity.setLockedUntil(lockedUntil);
    }
    
    return identity;
}
