set(Sources "")

list(APPEND Sources

  # Core
  "Core/FrameCounter.cpp"
  "Core/Profiler.cpp"
  "Core/Print.cpp"
  "Core/Logger.cpp"
  "Core/ReferenceCounted.cpp"
  "Core/Object.cpp"
  "Core/Delegates.cpp"
  "Core/Variant.cpp"
  
  # Audio
  "Audio/AudioSystem.cpp"

  "Graphics/WindowViewport.cpp"
  "Graphics/VulkanConversions.cpp"
  "Graphics/VulkanInstance.cpp"
  "Graphics/VulkanPhysicalDevice.cpp"
  "Graphics/VulkanDevice.cpp"
  "Graphics/VulkanBuffer.cpp"
  "Graphics/VulkanBufferFrameRing.cpp"
  "Graphics/VulkanImage.cpp"
  "Graphics/VulkanImageView.cpp"
  "Graphics/VulkanSampler.cpp"
  "Graphics/VulkanShader.cpp"
  "Graphics/VulkanReflectedBlock.cpp"
  "Graphics/VulkanReflectedDescriptorSet.cpp"
  "Graphics/VulkanDescriptorSetLayout.cpp"
  "Graphics/VulkanDescriptorSetLayoutCache.cpp"
  "Graphics/VulkanReflectedPushConstant.cpp"
  "Graphics/VulkanReflectedPipeline.cpp"
  "Graphics/VulkanPipelineLayoutCache.cpp"
  "Graphics/VulkanPipeline.cpp"
  "Graphics/VulkanDescriptorSetAllocatorCache.cpp"
  "Graphics/VulkanDescriptorSet.cpp"
  "Graphics/VulkanSwapchain.cpp"
  "Graphics/VulkanMaterial.cpp"
  "Graphics/VulkanMaterialInstance.cpp"
  "Graphics/VulkanMesh.cpp"
  "Graphics/RenderData.cpp"
  "Graphics/Viewport.cpp"
  "Graphics/Renderer.cpp"
  "Graphics/GraphicsSystem.cpp"

  "Window/Display.cpp"
  "Window/Window.cpp"
  "Window/Input.cpp"
  "Window/Keyboard.cpp"
  "Window/Mouse.cpp"

  # ImGui
  "ImGui/imgui.cpp"
  "ImGui/imgui_demo.cpp"
  "ImGui/imgui_draw.cpp"
  "ImGui/imgui_tables.cpp"
  "ImGui/imgui_widgets.cpp"
  "ImGui/imgui_impl_sdl3.cpp"
  "ImGui/imgui_impl_vulkan.cpp"
  "ImGui/implot.cpp"
  "ImGui/implot_items.cpp"
  "ImGui/implot_demo.cpp"
  "ImGui/ImGuizmo.cpp"
  "ImGui/ImGradient.cpp"
  "ImGui/ImGuiSystem.cpp"

  "Physics/PhysicsSystem.cpp"
  "Physics/BroadPhaseLayerImpl.cpp"
  "Physics/ObjectLayerPairFilterImpl.cpp"
  "Physics/ObjectVsBroadPhaseLayerFilterImpl.cpp"
  "Physics/PhysicsRenderer.cpp"

  "Resources/ResourceSystem.cpp"
  "Resources/Resource.cpp"
  "Resources/Sampler.cpp"
  "Resources/Sound.cpp"
  "Resources/Shader.cpp"
  "Resources/Material.cpp"
  "Resources/Texture.cpp"
  "Resources/Texture2D.cpp"
  "Resources/NoiseTexture2D.cpp"
  "Resources/MaterialInstance.cpp"
  "Resources/Mesh.cpp"
  "Resources/Model.cpp"
  "Resources/Scene.cpp"

  "Scene/Node.cpp"
  "Scene/Node3D.cpp"
  "Scene/AudioSource3D.cpp"
  "Scene/AudioListener3D.cpp"
  "Scene/MeshInstance3D.cpp"
  "Scene/MultiMeshInstance3D.cpp"
  "Scene/Camera3D.cpp"
  "Scene/FlyCamera3D.cpp"
  "Scene/Shape3D.cpp"
  "Scene/CylinderShape3D.cpp"
  "Scene/PhysicsBody3D.cpp"
  "Scene/CharacterBody3D.cpp"
  "Scene/NodeFilterIterator.cpp"
  "Scene/SceneSystem.cpp"
  "Scene/Orbit3D.cpp"
  "Scene/Sky3D.cpp"
  "Scene/SceneExporter.cpp"
  "Scene/SceneImporter.cpp"

  "Social/Discord.cpp"

  "Editor/DebugEditor.cpp"
  "Editor/SettingsEditor.cpp"
  "Editor/Editor.cpp"
  "Editor/HierarchyEditor.cpp"
  "Editor/InspectorEditor.cpp"
  "Editor/EditorSystem.cpp"
  "Editor/ToolbarEditor.cpp"
  "Editor/ViewportEditor.cpp"

  "Core/ClassDB.cpp"
  "Engine/System.cpp"
  "Engine/Engine.cpp"

  "Core/Main.cpp"
  )

add_executable(Bluemetal ${Sources})

set_property(TARGET Bluemetal PROPERTY CXX_STANDARD 20)

target_include_directories(Bluemetal PUBLIC ${Vulkan_INCLUDE_DIR} "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(Bluemetal PUBLIC 
  glm::glm-header-only
  spdlog::spdlog
  spirv-reflect-static
  argparse
  SDL3::SDL3 
  fmt::fmt
  FastNoise2
  FMOD
  volk
  GPUOpen::VulkanMemoryAllocator
  nlohmann_json
  qoixx::qoixx
  tinygltf
  Jolt::Jolt
  discord_social_sdk
  ${Vulkan_LIBRARY})

target_precompile_headers(Bluemetal PRIVATE "Precompiled.h")