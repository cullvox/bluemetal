#pragma once

#include <cstdint>
#include <type_traits>
#include <vector>
#include <string_view>
#include <span>

#include "Core/Print.h"
#include "Core/ClonePtr.h"
#include "Core/Reflection/Property.h"

namespace bl
{

class Object;

using ObjectInstantiationFunc = Object* (* )();

class ClassData
{
    friend class ClassDB;

    std::string_view name = "";
    std::string_view parentClassName = "";
    ObjectInstantiationFunc instantiationFunc = nullptr;
    std::vector<ClonePtr<Property>> properties = {};
    std::vector<Property*> userPropertyPointers = {};
    std::unordered_map<std::string_view, std::size_t> nameToPropertyIndex = {};

public:
    ClassData() = default;
    ClassData(const ClassData&) = delete;
    ClassData(ClassData&&) = default;

    ClassData& operator=(const ClassData&) = delete;
    ClassData& operator=(ClassData&&) = default;

    /** @brief Returns the name of the class represented here. */
    std::string_view GetClassName() const;

    /** @brief Returns the name of the parent class. */
    std::string_view GetParentClassName() const;

    /** @brief Returns the class data for this objects parent. */
    ClassData* GetParentClass();

    /** @brief Returns all the properties that this represented class contains, not any parent or child classes. */
    std::span<Property*> GetProperties();

    /** @brief Finds a property in the heirarchy from the root Object class to whatever class this may represent. */
    Property* FindPropertyInHeirarchy();

    /** @brief Instantiates an object of this class type. */
    Object* Instantiate() const;

    /** @brief Determines if a class can be cast down to another type. */
    bool IsChildOf(std::string_view name);

    /**
     * @brief Iterate through all properties on a class.
     */
    void ForEachProperty(std::function<void(Property*)> propertyIterator);

};

template<typename T>
concept EnumType = requires {
    std::is_integral_v<T>;
    std::is_same_v<std::underlying_type_t<T>, int64_t>;
};

struct EnumData
{
    friend class ClassDB;

    EnumData() = default;
    EnumData(const EnumData&) = delete;
    EnumData(EnumData&&) = default;
    EnumData& operator=(const EnumData&) = delete;
    EnumData& operator=(EnumData&&) = default;

    std::string_view name;
    std::size_t typeHash;
    std::unordered_map<std::string_view, int64_t> nameToValue;
    std::unordered_map<int64_t, std::string_view> valueToName;
    std::vector<std::pair<std::string_view, int64_t>> values;

public:
    /** @brief Returns the name of the this represented enum. */
    std::string_view GetEnumName() const;

    /** @brief Returns all the name value pairs. */
    std::span<const std::pair<std::string_view, int64_t>> GetEnumValues() const;

    template<EnumType T>
    std::span<std::pair<std::string_view, T>> GetEnumValues() const {
        if (typeid(T).hash_code() != typeHash) {
            throw std::runtime_error("Invalid enum type operating on enum data!");
        }

        auto values = GetEnumValues();
        return span(reinterpret_cast<std::pair<std::string_view, T>*>(values.data()), values.size());
    }

    /** @brief Returns the name of a specific value. */
    std::string_view GetEnumValueName(int64_t value) const;

    bool EnumValueExists(std::string_view nameValue) const
    {
        return nameToValue.contains(nameValue);
    }

    bool EnumValueExists(int64_t value) const
    {
        return valueToName.contains(value);
    }

    bool GetEnumValue(std::string_view nameValue, int64_t& value) const
    {
        auto it = nameToValue.find(nameValue);
        if (it == nameToValue.end()) {
            return false;
        }

        value = it->second;
        return true;
    }

    template<EnumType T>
    std::string_view GetEnumValueName(T value) const {
        if (typeid(T).hash_code() != typeHash) {
            throw std::runtime_error("Invalid enum type operating on enum data!");
        }

        auto it = valueToName.find(value);
        if (it == valueToName.end())
            return "";
        return it->second;
    }
};

/** @brief A database containing information about all the classes used in this engine. */
class ClassDB
{
    ClassDB();
    ~ClassDB();

    std::vector<ClassData> _classes;
    std::vector<std::string_view> _classNames;
    std::unordered_map<std::string_view, std::size_t> _nameToClassIndex;

    std::vector<EnumData> _enums;
    std::vector<std::string_view> _enumNames;
    std::unordered_map<std::string_view, std::size_t> _nameToEnumIndex;

public:

    static ClassDB* Get();

    Object* Instantiate(std::string_view className);

    template<typename T>
    void Register()
    {
        T::RegisterClass();
    }

    template<EnumType T>
    void RegisterEnum(std::string_view enumName, const std::vector<std::pair<std::string_view, T>>& values)
    {

        // Check if the class already exists.
        if (_nameToEnumIndex.contains(enumName)) {
            Print::Error("Could not register enum, \"{}\", as it already exists.", enumName);
            return;
        }

        // Create the class data and begin populating.
        EnumData data;
        data.name = enumName;
        data.typeHash = typeid(T).hash_code();
        data.values.reserve(values.size());

        // Build the name map and reverse map.
        for (const auto& value : values) {
            data.nameToValue.emplace(value.first, static_cast<int64_t>(value.second));
            data.valueToName.emplace(static_cast<int64_t>(value.second), value.first);
            data.values.push_back(std::make_pair(value.first, static_cast<int64_t>(value.second)));
        }

        _enums.emplace_back(std::move(data));

        // Set the mapped name to the index.
        _nameToEnumIndex[enumName] = _enums.size() - 1;

        _enumNames.push_back(enumName);
    }

    void RegisterClass(std::string_view className, std::string_view parentClassName, ObjectInstantiationFunc instantiationFunc);
    void RegisterVirtualClass(std::string_view className, std::string_view parentClassName);
    void RegisterProperty(std::string_view className, ClonePtr<Property> property);

    ClassData* FindClass(std::string_view name);
    const EnumData* FindEnum(std::string_view name);

    std::span<std::pair<std::string_view, int64_t>> GetEnumValues(std::string_view enumName);
    std::string_view GetEnumValueName(std::string_view enumName, int64_t value);    

    bool HasClass(std::string_view name);
    std::span<const std::string_view> GetClassNames() const;
    std::span<Property*> GetClassProperties(const std::string_view name);

    Property* FindPropertyInClassRecursive(std::string_view name, std::string_view property);

    std::string_view GetClassParent(const std::string_view className);

    bool IsEnumValid(const std::string_view enumType, int64_t value);
};


} // namespace bl