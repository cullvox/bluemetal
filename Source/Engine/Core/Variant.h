#pragma once

#include "Math/Math.h"
#include "Reference.h"

namespace bl {

class Object;

struct EnumValue
{
    std::string_view type;
    int64_t value;
};

using Variant = std::variant<
    Ref<Object>, 
    EnumValue,
    int64_t,
    bool,
    float, 
    double, 
    glm::vec2, 
    glm::vec3, 
    glm::vec4, 
    glm::quat, 
    glm::mat4, 
    std::string,
    std::vector<Ref<Object>>,
    std::vector<EnumValue>,
    std::vector<int64_t>,
    std::vector<bool>,
    std::vector<float>,
    std::vector<double>,
    std::vector<glm::vec2>,
    std::vector<glm::vec3>,
    std::vector<glm::vec4>,
    std::vector<glm::mat4>,
    std::vector<std::string>>;

template<typename VariantType, typename T, std::size_t index = 0>
constexpr std::size_t VariantTypeIndex() {
    static_assert(std::variant_size_v<VariantType> > index, "Type not found in variant");

    // Support object pointers as a special case since we want to be able to use them for any object type.
    if constexpr (std::is_same_v<std::variant_alternative_t<index, VariantType>, Object*>) {
        if constexpr (std::is_pointer_v<T> && std::is_base_of_v<Object, std::remove_pointer_t<T>>) {
            return index;
        } else {
            return VariantTypeIndex<VariantType, T, index + 1>();
        }
    } else if constexpr (std::is_same_v<std::variant_alternative_t<index, VariantType>, T>) {
        return index;
    } else {
        return VariantTypeIndex<VariantType, T, index + 1>();
    }
}

enum class VariantType
{
    eObject           = VariantTypeIndex<Variant, Ref<Object>>(),
    eEnumeration      = VariantTypeIndex<Variant, EnumValue>(),
    eInteger          = VariantTypeIndex<Variant, int64_t>(),
    eBoolean          = VariantTypeIndex<Variant, bool>(),
    eFloat =            VariantTypeIndex<Variant, float>(),
    eDouble =           VariantTypeIndex<Variant, double>(),
    eVector2 =          VariantTypeIndex<Variant, glm::vec2>(),
    eVector3 =          VariantTypeIndex<Variant, glm::vec3>(),
    eVector4 =          VariantTypeIndex<Variant, glm::vec4>(),
    eMatrix4 =          VariantTypeIndex<Variant, glm::mat4>(),
    eString =           VariantTypeIndex<Variant, std::string>(),
    eObjectArray =      VariantTypeIndex<Variant, std::vector<Ref<Object>>>(),
    eEnumerationArray = VariantTypeIndex<Variant, std::vector<EnumValue>>(),
    eIntegerArray =     VariantTypeIndex<Variant, std::vector<int64_t>>(),
    eBooleanArray =     VariantTypeIndex<Variant, std::vector<bool>>(),
    eFloatArray =       VariantTypeIndex<Variant, std::vector<float>>(),
    eDoubleArray =      VariantTypeIndex<Variant, std::vector<double>>(),
    eVector2Array =     VariantTypeIndex<Variant, std::vector<glm::vec2>>(),
    eVector3Array =     VariantTypeIndex<Variant, std::vector<glm::vec3>>(),
    eVector4Array =     VariantTypeIndex<Variant, std::vector<glm::vec4>>(),
    eMatrix4Array =     VariantTypeIndex<Variant, std::vector<glm::mat4>>(),
    eStringArray =      VariantTypeIndex<Variant, std::vector<std::string>>(),
};

template<typename T>
constexpr VariantType GetVariantType()
{
    return static_cast<VariantType>(VariantTypeIndex<Variant, T>());
}

void to_json(nlohmann::json& j, EnumValue const& v);
void from_json(nlohmann::json const& j, EnumValue& v);

void to_json(nlohmann::json& j, Variant const& v);
void from_json(nlohmann::json const& j, Variant& v);

}