#pragma once

#include "Node.h"

namespace bl
{

class SceneImporter
{

public:
    SceneImporter();
    ~SceneImporter();

    std::unique_ptr<Node> BuildScene(const nlohmann::json& scene);

};

} // namespace bl