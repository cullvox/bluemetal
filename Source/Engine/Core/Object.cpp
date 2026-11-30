#include "Object.h"
#include "Engine/Engine.h"
#include "Core/ClassDB.h"
#include "Core/ClassDB.h"
#include "Reflection/Property.h"

namespace bl
{

Object::Object()
{
}

Object::Object(const Object& rhs)
{
}

Object::~Object()
{
}

Object& Object::operator=(const Object& other)
{
    for (auto& property : other._instanceProperties)
        _instanceProperties.emplace_back(ClonePtr<Property>(property->Clone()));

    return *this;
}

Object& Object::operator=(Object&& other)
{
    _instanceProperties = std::move(other._instanceProperties);
    _instancePropertiesPointers = other._instancePropertiesPointers;
    _nameToPropertyIndex = other._nameToPropertyIndex;
    return *this;
}

std::span<Property*> Object::GetInstanceProperties()
{
    return _instancePropertiesPointers;
}

void Object::AddInstanceProperty(ClonePtr<Property> property)
{
    _instanceProperties.push_back(std::move(property));
    _nameToPropertyIndex[_instanceProperties.back()->GetName()] = _instanceProperties.size() - 1;
    _instancePropertiesPointers.push_back(_instanceProperties.back().Get());
}

Engine* Object::GetEngine()
{
    return Engine::Get();
}

Variant Object::Get(std::string_view name)
{
    ClassDB* db = ClassDB::Get();

    // Look for the property in the class db.
    auto property = db->FindPropertyInClassRecursive(GetClassName(), name);
    if (property) 
        return property->Get(this);

    // Look through the instance properties.
    auto it = _nameToPropertyIndex.find(name);
    if (it == _nameToPropertyIndex.end()) {
        Print::Error("Invalid property name to get from object.");
        return NULL;
    }

    return _instanceProperties[it->second]->Get(this);
}

void Object::Set(std::string_view name, const Variant& value)
{

    // Look for the property in the class db.
    auto property = ClassDB::Get()->FindPropertyInClassRecursive(GetClassName(), name);
    if (property) 
        return property->Set(this, value);

    // Look through the instance properties.
    auto it = _nameToPropertyIndex.find(name);
    if (it == _nameToPropertyIndex.end()) {
        Print::Error("Invalid property name ({}) to set on object.", name);
        return;
    }

    return _instanceProperties[it->second]->Set(this, value);
}

bool Object::IsA(std::string_view className)
{
    ClassDB* db = ClassDB::Get();

    std::string_view currentClass = GetClassName();
    while (!currentClass.empty()) {
        if (currentClass == className) {
            return true;
        }

        currentClass = db->GetClassParent(currentClass);
    }

    return false;
}

void Object::RegisterClass()
{
    auto db = ClassDB::Get();
    db->RegisterClass("Object", "", &Object::Create);
}

nlohmann::json Object::Pack()
{
    nlohmann::json package;


    package["class"] = GetClassName();

    // Retrieve class property information for saving.

    nlohmann::json& properties = package["properties"];

    auto classData = ClassDB::Get()->FindClass(GetClassName());
    classData->ForEachProperty([this, &properties](Property* property) {
        if ((property->GetFlags() & PropertyFlags::Editor) != PropertyFlags::None)
            properties[property->GetName()] = property->Get(this);
    });

    nlohmann::json& instanceProperties = package["instanceProperties"];

    for (auto property : GetInstanceProperties()) {
        if ((property->GetFlags() & PropertyFlags::Editor) != PropertyFlags::None)
            instanceProperties[property->GetName()] = property->Get(this);
    }

    return package;
}

void to_json(nlohmann::json& json, Object& object)
{
    json = object.Pack();
}

void from_json(nlohmann::json& json, Object& object)
{
    throw std::runtime_error("Still need to work on unpacking.");
}

} // namespace bl