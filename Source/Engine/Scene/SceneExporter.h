#pragma once

#include "Node.h"

namespace bl
{

class SceneExporter
{
public:
    SceneExporter();
    ~SceneExporter();

    nlohmann::json Export(Node* rootNode);

};

} // namespace bl