#include "ResourceSystem.h"
#include "Core/Print.h"
#include "Resources/Resource.h"
#include "Core/ClassDB.h"
#include "Core/Reference.h"

namespace bl {

ResourceSystem::ResourceSystem()
{
}

ResourceSystem::~ResourceSystem()
{
    ReleaseAll();
}

ResourceSystem* ResourceSystem::Get()
{
    static ResourceSystem system;
    return &system;
}

Ref<Resource> ResourceSystem::Load(const std::filesystem::path& path)
{

    // Check if the resource already exists.
    auto it = _resources.find(path);
    if (it != _resources.end()) {
        // Load the resource and we're done.
        if (!it->second->IsLoaded())
            it->second->Load();

        it->second->SetLoaded(true);
        return it->second;
    }

    std::filesystem::path resourcePath = path;
    // If this path isn't an existing path, it may be a sub-resource path.
    if (!std::filesystem::exists(path)) {

        std::filesystem::path currentPath = path;
        // If this does not exist, it may be the child resource of another resource with this path.
        // Look for the base json file that might own this file.

        while(!currentPath.empty()) {
        
            if (std::filesystem::exists(currentPath)) {
                if (currentPath.extension() == ".json") {
                    // We may have found our root resource.
                    // This is the file we'll try loading.
                    resourcePath = currentPath;
                }

                // This is a file, but it's not one of our resource files.
                // Something may have went wrong and we could have received an invalid path.

                Print::Error("Invalid path given to resource system load: {}", path);
                throw std::runtime_error("Invalid resource path!");
            }
            currentPath = currentPath.parent_path();
        }
    }


    std::ifstream file(resourcePath);
    nlohmann::json json;

    std::string classType;
    try {
        file >> json;
        classType = json["class"].get<std::string>();
    } catch (const std::exception& e) {
        
    }

    // Find a system to create the resource.
    ClassData* data = ClassDB::Get()->FindClass(classType);

    if (!data) {
        throw std::runtime_error("Could not find a resource class in class database!");
    }

    if (!data->IsChildOf("Resource")) {
        throw std::runtime_error("Object type is not based on a resource!");
    }

    Ref<Resource> res = Ref<Resource>(data->Instantiate()->As<Resource>());
    res->SetJson(json);
    res->SetPath(path);
    _resources[path] = res;

    // Create/load the resource since it doesn't exist.
    try {
        res->Load();
        res->SetLoaded(true);
        
    } catch (const std::exception& e) {
        Print::Error("Could not load resource: {}, {}", path, e.what());
        _resources.extract(path);
        return {};
    }

    return res;
}

void ResourceSystem::UnloadUnreferenced()
{
}

void ResourceSystem::ReleaseAll()
{
    for (auto& [name, resource] : _resources)
        resource->Release();

    _resources.clear();
}

} // namespace bl