#include "Variant.h"
#include "ClassDB.h"
#include "Object.h"
#include "Resources/Resource.h"
#include "Resources/ResourceSystem.h"

namespace bl {

void to_json(nlohmann::json& j, EnumValue const& v) {
    j["type"] = v.type;
    j["value"] = bl::ClassDB::Get()->GetEnumValueName(v.type, v.value);
}

void from_json(nlohmann::json const& j, EnumValue& v) {
    const EnumData* e = ClassDB::Get()->FindEnum(j.value<std::string>("type", ""));
    if (!e) {
        throw std::runtime_error("Could not serialize an invalid enum type to.");
    }

    v.type = e->GetEnumName();
    v.value = j.value<uint64_t>("value", 0);
}

void to_json(nlohmann::json& j, Variant const& v) {
    std::visit([&](auto&& value) {
        using T = std::decay_t<decltype(value)>;

        // Pack variant objects into json.
        if constexpr (std::is_same_v<T, bl::Ref<bl::Object>>) {
            j = value.GetMutable()->Pack();
        } else if constexpr (std::is_same_v<T, std::vector<bl::Ref<bl::Object>>>) {
            for (auto& obj : value) {
                j.push_back(obj.GetMutable()->Pack());
            }
        } else {
            j = std::forward<decltype(value)>(value);
        }
    }, v);
}

void from_json(nlohmann::json const& j, Variant& v) {

    // If the value is a number of any kind.
    if (j.is_number()) {
        if (j.is_number_float()) {
            v = j.get<float>();
        } else if (j.is_number_integer() || j.is_number_unsigned()) {
            v = j.get<int64_t>();
        } else {
            Print::Warn("Undefined number type from json, zeroing.");
            v = 0LL;
        }

        return;
    }

    if (j.is_boolean()) {
        v = j.get<bool>();
        return;
    }

    if (j.is_string()) {
        v = j.get<std::string>();
        return;
    }


    // If json is an object it can only be so many things.
    if (j.is_object()) {

        // An object can be a vec2, vec3, vec4, quat.
        if (j.contains("x") && j["x"].is_number_float()
         && j.contains("y") && j["y"].is_number_float()) {

            if (j.size() == 2) {
                v = glm::vec2(
                            j["x"].get<float>(),
                            j["y"].get<float>());
            } else if (j.contains("z") && j["z"].is_number_float()) {

                if (j.size() == 3) {
                    v = glm::vec3(
                            j["x"].get<float>(),
                            j["y"].get<float>(),
                            j["z"].get<float>());
                } else if (j.size() == 4 && j.contains("w") && j["w"].is_number_float()) {

                    if (j.items().begin().key() == "w") {
                        v = glm::quat(
                            j["w"].get<float>(),
                            j["x"].get<float>(),
                            j["y"].get<float>(),
                            j["z"].get<float>());
                    } else {
                        v = glm::vec4(
                            j["x"].get<float>(),
                            j["y"].get<float>(),
                            j["z"].get<float>(),
                            j["w"].get<float>());
                    }
                } else {
                    // Invalid
                    Print::Warn("Invalid vector type in converting json to variant!");
                }
            }

            return;
        }

        // Determine if object is an enum type.
        if (j.size() == 2
         && j.contains("type") && j["type"].is_string()
         && j.contains("value") && j["value"].is_string()) {

            // Determine if the enum is a real type.
            std::string type = j["type"].get<std::string>();
            const EnumData* data = ClassDB::Get()->FindEnum(type);
            if (!data) {
                Print::Warn("Invalid enum type given for enum variant.");
                v = {};
                return;
            }

            // Retrieve the underlying integer enum value from the class database.
            std::string value = j["value"].get<std::string>();
            int64_t intValue = 0;
            if (!data->GetEnumValue(value, intValue)) {
                Print::Warn("Invalid enum value given for enum variant.");
                v = {};
                return;
            }

            v = EnumValue{data->GetEnumName(), intValue}; // Return the string view of the enum name since it's never deleted.
            return;
        }

        // Determine if object is a class/node object.
        if (j.contains("class") && j["class"].is_string()) {
            ClassData* data = ClassDB::Get()->FindClass(j["class"].get<std::string>());

            if (!data) {
                Print::Warn("Invalid class type not found in class DB when instantiating in variant.");
                v = {};
                return;
            }

            if (data->IsChildOf("Resource")) {
                if (j.contains("path") && j["path"].is_string()) {
                    v = ResourceSystem::Get()->Load(j["path"].get<std::string>()).Cast<Object>();
                    return;
                }
            }


            Object* obj = data->Instantiate();

            if (!obj) {
                Print::Error("When instantiating a json vaue, could not create class!");
                return;
            }

            // Load all properties.
            if (j.contains("properties") && j["properties"].is_object()) {
                for (auto& [name, property] : j["properties"].items()) {
                    Variant propertyVariant = {};
                    from_json(property, propertyVariant);
                    obj->Set(name, propertyVariant);
                }
            }

            // Load all instance properties.
            if (j.contains("instanceProperties") && j["instanceProperties"].is_object()) {
                for (auto& [name, property] : j["properties"].items()) {
                    Variant propertyVariant = {};
                    from_json(property, propertyVariant);
                    //obj->AddInstanceProperty(name, propertyVariant);
                }
            }
        }
    }

    // If json is an array it can only be so many things.
    
    if (j.is_array()) {

        nlohmann::json::value_t arrayType = j.size() > 1 ? j[0].type() : nlohmann::json::value_t::null;

        switch (arrayType) {
            case nlohmann::json::value_t::array:
                Print::Warn("Arrays within arrays are not supported for variant values.");
                v = {};
                return;
            case nlohmann::json::value_t::boolean:
                v = j.get<std::vector<bool>>();
                break;
            case nlohmann::json::value_t::number_integer:
            case nlohmann::json::value_t::number_unsigned:
                v = j.get<std::vector<int64_t>>();
                break;
            case nlohmann::json::value_t::number_float:
                v = j.get<std::vector<float>>();
                break;
            case nlohmann::json::value_t::string:
                v = j.get<std::vector<std::string>>();
                break;
            case nlohmann::json::value_t::object: {

                // Objects are a little more complicated, we can convert them to variants and then back to their values.
                std::vector<Ref<Object>> arrayObject;
                std::vector<EnumValue> arrayEnum;
                std::vector<glm::vec2> arrayVec2;
                std::vector<glm::vec3> arrayVec3;
                std::vector<glm::vec4> arrayVec4;
                std::vector<glm::mat4> arrayMat4;

                // Convert the first element to get the type of object and add it to our array.
                Variant first;
                from_json(j, first);

                VariantType type = static_cast<VariantType>(first.index());

                auto placeInType = [&](Variant& val) {
                    switch (type) {
                    case VariantType::eObject:
                        arrayObject.emplace_back(std::get<Ref<Object>>(val));
                        break;
                    case VariantType::eVector2:
                        arrayVec2.emplace_back(std::get<glm::vec2>(val));
                        break;
                    case VariantType::eVector3:
                        arrayVec3.emplace_back(std::get<glm::vec3>(val));
                        break;
                    case VariantType::eVector4:
                        arrayVec4.emplace_back(std::get<glm::vec4>(val));
                        break;
                    case VariantType::eEnumeration:
                        arrayEnum.emplace_back(std::get<EnumValue>(val));
                        break;
                    default:
                        Print::Warn("Invalid variant type for array!");
                        v = {};
                        return;
                    }
                };

                placeInType(first);

                for (auto& value : j) {
                    Variant var;
                    from_json(value, var);

                    placeInType(var);
                }

                switch (type) {
                case VariantType::eObject:
                    v = arrayObject;
                    break;
                case VariantType::eVector2:
                    v = arrayVec2;
                    break;
                case VariantType::eVector3:
                    v = arrayVec3;
                    break;
                case VariantType::eVector4:
                    v = arrayVec4;
                    break;
                case VariantType::eEnumeration:
                    v = arrayEnum;
                    break;
                default:
                    Print::Warn("Invalid variant type for array.");
                    v = {};
                    return;
                }

            } break;
            default:
                Print::Warn("Invalid variant array type in json value.");
        }
    }

    Print::Warn("Invalid variant type cannot be processed from json.");
    v = {};
    return;
}


}