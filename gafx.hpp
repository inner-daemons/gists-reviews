#pragma once

#include <SDL3/SDL_gpu.h>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>

#define GAFX_ENABLE_ENUM_BITMASK(EnumType)                                     \
  inline EnumType operator|(EnumType a, EnumType b) {                          \
    using T = std::underlying_type_t<EnumType>;                                \
    return static_cast<EnumType>(static_cast<T>(a) | static_cast<T>(b));       \
  }                                                                            \
  inline EnumType operator&(EnumType a, EnumType b) {                          \
    using T = std::underlying_type_t<EnumType>;                                \
    return static_cast<EnumType>(static_cast<T>(a) & static_cast<T>(b));       \
  }

#define GAFX_UNIQUE(T)                                                         \
  T(const T &) = delete;                                                       \
  T &operator=(const T &) = delete;                                            \
  T(T &&) = default;                                                           \
  T &operator=(T &&) = default;

namespace Gafx {

// SDL3 GPU reexports

// TODO

// Opaque type declarations to be used later

class Buffer;
class CommandBuffer;
class ComputePass;
class ComputePipeline;
class CopyPass;
class Device;
class Fence;
class RenderPipeline;
class RenderPass;
class Sampler;
class Shader;
class ShaderSource;
class Texture;
class TransferBuffer;

// Bitflags

/// Carefully read through the notes on each backend before enabling them.
///
/// Backends in order of precedence, highest first:
/// Metal, Dx12, Vulkan, OpenGL.
enum class Backends : uint32_t {
  None = 0,
  /// Mainly for compatibility with old systems or old code which uses raw GL
  /// calls. Not recommended anymore. OpenGL 4.5 or higher is required.
  OpenGL = 1 << 0,
  /// Note:  Devices made in 2012-2017 can only be used if
  /// `DeviceFeatures::WriteSrgbTextures` is disabled.
  Metal = 1 << 1,
  /// Note: `pushDebugGroup` and `insertDebugLabel` may cause crashes if some
  /// debug libraries aren't installed. Enable `DeviceFlags::NoopDebugFunctions`
  /// to prevent this when not debugging.
  Dx12 = 1 << 2,
  /// Note: Vulkan support may be blocked by any of the OptionalVulkanFeatures
  /// flags being enabled on a device descriptor. This mainly affects older
  /// systems, particularly on android.
  Vulkan = 1 << 3,
  /// Vulkan, DX12 and Metal.
  AllModern = Metal | Dx12 | Vulkan,
  All = OpenGL | AllModern,
};
GAFX_ENABLE_ENUM_BITMASK(Backends)

/// How a buffer may be used.
///
/// `Vertex`, `Index` and `Indirect` are all mutually exclusive.
enum class BufferFlags : uint32_t {
  None = 0,
  Vertex = 1 << 0,
  Index = 1 << 1,
  Indirect = 1 << 2,
  GraphicsStorageRead = 1 << 3,
  ComputeStorageRead = 1 << 4,
  ComputeStorageWrite = 1 << 5,
  All = Vertex | Index | Indirect | GraphicsStorageRead | ComputeStorageRead |
        ComputeStorageWrite,
};
GAFX_ENABLE_ENUM_BITMASK(BufferFlags)

/// How a texture may be used.
///
/// `ColorTarget` and `DepthStencilTarget` are mutually exclusive. As are
/// `Sampler` and `GraphicsStorageRead`.
enum class TextureFlags : uint32_t {
  None = 0,
  Sample = 1 << 0,
  ColorTarget = 1 << 1,
  DepthStencilTarget = 1 << 2,
  GraphicsStorageRead = 1 << 3,
  ComputeStorageRead = 1 << 4,
  ComputeStorageWrite = 1 << 5,
  /// Required for shaders that both read and write the texture, including
  /// atomics. Data races are your responsibility to avoid
  ComputeStorageSimultaneousReadWrite = 1 << 6,
  All = Sample | ColorTarget | DepthStencilTarget | GraphicsStorageRead |
        ComputeStorageRead | ComputeStorageWrite |
        ComputeStorageSimultaneousReadWrite,
};
GAFX_ENABLE_ENUM_BITMASK(TextureFlags)

enum class ColorComponentFlags : uint32_t {
  None = 0,
  Red = 1 << 0,
  Green = 1 << 1,
  Blue = 1 << 2,
  Alpha = 1 << 3,
  Rgb = Red | Green | Blue,
  Rgba = Rgb | Alpha,
  All = Rgba,
};
GAFX_ENABLE_ENUM_BITMASK(ColorComponentFlags)

enum class DeviceFlags : uint32_t {
  None = 0,
  /// Enable debug mode, including validation layers and such.
  DebugMode = 1 << 0,
  /// Make debug functions like insertDebugLabel actually have an effect. These
  /// may hurt performance but more significantly they require a library to be
  /// installed to use on DX12. Therefore, when running in debug mode on
  /// arbitrary systems, this might have to be disabled.
  EnableDebugFunctions = 1 << 1,
  /// Make passing debug names to buffer and texture descriptors have an effect.
  /// This may be disabled at runtime to avoid manually passing none in every
  /// location.
  EnableDebugNames = 1 << 2,
  /// Prefer a non-discrete card.
  PreferLowPower = 1 << 3,
  /// Enables all debug extensions.
  DebugAll = DebugMode | EnableDebugFunctions | EnableDebugNames,
  All = DebugAll | PreferLowPower,
};
GAFX_ENABLE_ENUM_BITMASK(DeviceFlags)

enum class DeviceFeatures : uint32_t {
  None = 0,
  /// Whether the application may use clip distances in shaders.
  ///
  /// Disabling this allows running vulkan on "some older Android devices"
  /// according to SDL docs.
  ClipDistance = 1 << 0,
  /// Whether the application may disable depth clipping on render pipelines.
  ///
  /// Disabling this allows running vulkan on "some older Android devices"
  /// according to SDL docs.
  DepthClamp = 1 << 1,
  /// Whether the application may call draw() or similar with firstInstance !=
  /// 0.
  ///
  /// Disabling this allows running vulkan on "some older Android devices"
  /// according to SDL docs.
  DrawIndirectFirstInstance = 1 << 2,
  /// Whether the application may create anisotropic samplers.
  ///
  /// Disabling this allows running vulkan on "some older Android devices"
  /// according to SDL docs. Disabling this also enables running on GL versions
  /// prior to 4.6.
  SamplerAnisotropy = 1 << 3,
  /// Whether any shaders will require to use more than 8 storage resources
  /// (storage textures and storage buffers, both read and write).
  ///
  /// Disabling this allows running on Intel Haswell and Broadwell GPUs with
  /// DX12.
  MoreThan8StorageResources = 1 << 4,
  /// Whether the application is allowed to write to Srgb storage textures. This
  /// includes using it as a render target.
  ///
  /// Disabling this allows running on the first generation of Macs to support
  /// Metal. This is deprecated and not recommended anyway however.
  WriteSrgbTextures = 1 << 5,
  OptionalVulkanFeatures =
      ClipDistance | DepthClamp | DrawIndirectFirstInstance | SamplerAnisotropy,
  All = ClipDistance | DepthClamp | DrawIndirectFirstInstance |
        SamplerAnisotropy | MoreThan8StorageResources | WriteSrgbTextures,
};
GAFX_ENABLE_ENUM_BITMASK(DeviceFeatures)

// Enums

enum class ShaderFormat : uint32_t {
  Slang = 0,
  Spirv = 1,
  Glsl = 2,
  Hlsl = 3,
  Dxil = 4,
  Dxbc = 5,
  Metal = 6,
  Metallib = 7,
};

enum class ShaderStage : uint32_t {
  Vertex = 0,
  Fragment = 1,
  Compute = 2,
};

enum class TransferBufferType : uint32_t { Upload, Download };

enum class IndexBufferType {
  Int16 = 0,
  Int32 = 1,
};

// Other types

struct SwapchainTextureInfo {
  /// Only valid to use in the CommandBuffer that acquired this.
  std::shared_ptr<Texture> texture;
  uint32_t width;
  uint32_t height;
};

struct UniformBufferInfo {
  std::string name;
  uint32_t bufferSize;
};

struct ShaderVertexAttribute {
  std::string name;
  uint32_t location;
  SDL_GPUVertexElementFormat format;
};

/// Stores the entire layout inline, no allocations, assuming the
/// names are all reasonably short.
class ShaderInterface {
public:
  ShaderStage shaderStage;
  /// <= 16
  uint32_t samplerCount;
  std::array<std::string, 16> samplerNames;
  /// <= 16
  uint32_t readonlyStorageTextureCount;
  std::array<std::string, 16> readonlyStorageTextureNames;
  /// <= 16
  uint32_t readonlyStorageBufferCount;
  std::array<std::string, 16> readonlyStorageBufferNames;
  /// <= 16
  uint32_t readWriteStorageTextureCount;
  std::array<std::string, 16> readWriteStorageTextureNames;
  /// <= 16
  uint32_t readWriteStorageBufferCount;
  std::array<std::string, 16> readWriteStorageBufferNames;
  /// <= 16
  uint32_t uniformBufferCount;
  std::array<UniformBufferInfo, 16> uniformBufferInfos;
  /// <= 16
  uint32_t vertexAttributeCount;
  std::array<ShaderVertexAttribute, 16> vertexAttributeInfos;
};

// Descriptors

struct DeviceDescriptor {
  /// Which backends are allowed to be used.
  Backends backends = Backends::All;
  DeviceFlags flags = DeviceFlags::None;
  DeviceFeatures requiredFeatures = DeviceFeatures::None;
  /// Limit the number of frames in flight. Usually 2 is a good option.
  uint32_t allowedFramesInFlight = 2;
};

struct BufferDescriptor {
  BufferFlags flags;
  uint32_t size;
  bool cycle;
  /// Debug name.
  std::optional<const char *> name;
};

struct ComputePipelineDescriptor {
  std::shared_ptr<Shader> shader;
  uint32_t threadCountX;
  uint32_t threadCountY;
  uint32_t threadCountZ;
};

struct RenderPipelineDescriptor {
  // Shaders
  std::shared_ptr<Shader> vertexShader;
  std::shared_ptr<Shader> fragmentShader;

  // Taken directly from SDL's SDL_GPUGraphicsPipelineCreateInfo
  SDL_GPUVertexInputState vertexInputState;
  SDL_GPUPrimitiveType primitiveType;
  SDL_GPURasterizerState rasterizerState;
  SDL_GPUMultisampleState multisampleState;
  SDL_GPUDepthStencilState depthStencilState;
  SDL_GPUGraphicsPipelineTargetInfo renderTargetInfo;
};

struct ShaderSourceDescriptor {
  const void *data;
  uint32_t length;
  ShaderFormat format;
};

typedef SDL_GPUSamplerCreateInfo SamplerDescriptor;

struct ShaderDescriptor {
  std::string entryPoint;
  std::optional<std::shared_ptr<ShaderInterface>> overrideInterface;
};

struct TextureDescriptor {
  SDL_GPUTextureType type;
  SDL_GPUTextureFormat format;
  TextureFlags flags;
  uint32_t width;
  uint32_t height;
  uint32_t depthOrArrayLayers;
  uint32_t numMipmapLevels;
  SDL_GPUSampleCount sampleCount;

  std::optional<const char *> name;
};

struct TransferBufferDescriptor {
  TransferBufferType type;
  uint32_t size;
};

// Opaque types (interfaces)

class Buffer {
  // Internals
public:
  virtual ~Buffer();
};

class CommandBuffer {
  // Internals
public:
  GAFX_UNIQUE(CommandBuffer)
  ~CommandBuffer();

  void cancel();

  /// May block if wait is true. Even when waiting, this may return nothing if
  /// e.g. the window is minimized. Depends on the allowedFramesInFlight field
  /// in the DeviceDescriptor. Must be called from the thread that created the
  /// window.
  ///
  /// Cannot be used while any pass is active.
  std::optional<SwapchainTextureInfo>
  acquireSwapchainTexture(SDL_Window *window, bool wait);
  /// Cannot be used while any pass is active.
  void generateMipmapsForTexture(const Texture &texture);
  /// Cannot be used while any pass is active.
  void blitTextures(); // TODO: parameters

  /// Can be used even while a pass is active.
  void insertDebugLabel(const char *label);
  /// Can be used even while a pass is active.
  void pushDebugGroup(const char *label);
  /// Can be used even while a pass is active.
  void popDebugGroup();

  /// Cannot be used while any other pass is active.
  ComputePass beginComputePass();
  /// Noop that simply drops the pass.
  inline void endComputePass(ComputePass &&pass) {}

  /// Cannot be used while any other pass is active.
  CopyPass beginCopyPass();
  /// Noop that simply drops the pass.
  inline void endCopyPass(CopyPass &&pass) {}

  /// Cannot be used while any other pass is active.
  RenderPass beginRenderPass(); // TODO: parameters
  /// Noop that simply drops the pass.
  inline void endRenderPass(RenderPass &&pass) {}
};

/// Does not necessarily correspond 1-1 with SDL3 GPU's compute passes.
/// SDL3 requires that compute passes specify upfront all storage
/// buffers/textures that they may write to, and the layout for this. Therefore,
/// every time a pipeline with a new layout is bound, a new pass will be started
/// in SDL3. For that reason, there will be slightly more aggressive
/// synchronization than standard SDL3 compute passes.
class ComputePass {
  // Internals
public:
  GAFX_UNIQUE(ComputePass)
  ~ComputePass();

  /// Resets all bindings.
  void bindPipeline(std::shared_ptr<ComputePipeline> pipeline);
  void dispatch(uint32_t groupCountX, uint32_t groupCountY,
                uint32_t groupCountZ);
  void dispatchIndirect(const Buffer &buffer, uint32_t bufferOffset);

  // Resource bindings
  void setSampledTexture(std::string_view name, const Texture &texture,
                         const Sampler &sampler);
  void setSampledTexture(uint32_t index, const Texture &texture,
                         const Sampler &sampler);

  void setReadonlyStorageTexture(std::string_view name, const Texture &texture);
  void setReadonlyStorageTexture(uint32_t index, const Texture &texture);

  void setReadonlyStorageBuffer(std::string_view name, const Buffer &buffer);
  void setReadonlyStorageBuffer(uint32_t index, const Buffer &buffer);

  void setReadWriteStorageTexture(std::string_view name,
                                  const Texture &texture);
  void setReadWriteStorageTexture(uint32_t index, const Texture &texture);

  void setReadWriteStorageBuffer(std::string_view name, const Buffer &buffer);
  void setReadWriteStorageBuffer(uint32_t index, const Buffer &buffer);

  void pushUniformData(std::string_view name, const void *data,
                       uint32_t length);
  void pushUniformData(uint32_t index, const void *data, uint32_t length);
};

class ComputePipeline {
public:
  virtual ~ComputePipeline();
};

class CopyPass {
  // Internals
public:
  GAFX_UNIQUE(CopyPass)
  ~CopyPass();

  // TODO: parameters
  void copyTextureToTexture();
  void copyBufferToBuffer();
  void downloadBufferData();
  void downloadTextureData();
  void uploadBufferData();
  void uploadTextureData();
};

class Device {
public:
  static std::shared_ptr<Device> createDevice(const DeviceDescriptor &desc);
  virtual ~Device();

  // Creation functions
  virtual std::shared_ptr<Buffer> createBuffer(const BufferDescriptor &desc);
  virtual CommandBuffer createCommandBuffer();
  virtual std::shared_ptr<ComputePipeline>
  createComputePipeline(const ComputePipelineDescriptor &desc);
  virtual std::shared_ptr<RenderPipeline>
  createRenderPipeline(const RenderPipelineDescriptor &desc);
  virtual std::shared_ptr<Sampler> createSampler(const SamplerDescriptor &desc);
  virtual std::shared_ptr<ShaderSource>
  createShaderSource(const ShaderSourceDescriptor &desc);
  virtual std::shared_ptr<Texture> createTexture(const TextureDescriptor &desc);
  virtual std::shared_ptr<TransferBuffer>
  createTransferBuffer(const TransferBufferDescriptor &desc);

  // Window & swapchain stuff
  virtual void claimWindow(SDL_Window *window);
  virtual SDL_GPUTextureFormat getSwapchainTextureFormat(SDL_Window *window);
  virtual bool supportsPresentMode(SDL_Window *window,
                                   SDL_GPUPresentMode presentMode);
  virtual bool
  supportsSwapchainComposition(SDL_Window *window,
                               SDL_GPUSwapchainComposition composition);
  virtual bool configureSwapchain(SDL_Window *window,
                                  SDL_GPUPresentMode presentMode,
                                  SDL_GPUSwapchainComposition composition);

  virtual Fence submitCommandBuffer(CommandBuffer &&commandBuffer);

  virtual void waitForIdle();

  // Device information queries
  virtual Backends getBackend();
  virtual std::string_view getDriverName();
  virtual std::string_view getDriverVersion();
  virtual std::string_view getDriverInfo();
  virtual bool supportsTextureFormatUsage(SDL_GPUTextureFormat format,
                                          SDL_GPUTextureType type,
                                          TextureFlags flags);
  virtual bool supportsTextureFormatSampleCount(SDL_GPUTextureFormat format,
                                                SDL_GPUSampleCount count);
  virtual bool supportsShaderFormat(ShaderFormat format);
};

class Fence {
  // Internals
public:
  GAFX_UNIQUE(Fence)
  ~Fence();

  bool query();
  void wait();
};

class RenderPipeline {
public:
  virtual ~RenderPipeline();
};

class RenderPass {
  // Internals
public:
  GAFX_UNIQUE(RenderPass)
  ~RenderPass();

  /// Resets all bindings.
  void bindRenderPipeline(std::shared_ptr<RenderPipeline> pipeline);

  void setViewport(const SDL_GPUViewport &viewport);
  void setScissor(const SDL_Rect &rect);
  void setStencilReference(uint8_t value);
  void setBlendConstants(SDL_FColor constants);

  void draw(uint32_t firstVertex, uint32_t numVertices, uint32_t firstInstance,
            uint32_t numInstances);
  void drawIndexed(int32_t vertexOffset, uint32_t firstIndex,
                   uint32_t numIndices, uint32_t firstInstance,
                   uint32_t numInstances);
  void drawIndirect(const Buffer &buffer, uint32_t bufferOffset,
                    uint32_t drawCount);
  void drawIndexedIndirect(const Buffer &buffer, uint32_t bufferOffset,
                           uint32_t drawCount);

  void bindIndexBuffer(const Buffer &buffer, uint32_t offset,
                       IndexBufferType type);
  void bindVertexBuffer(uint32_t vertexBufferIndex, const Buffer &buffer,
                        uint32_t offset);
  // Vertex bindings
  void setVertexSampledTexture(std::string_view name, const Texture &texture,
                               const Sampler &sampler);
  void setVertexSampledTexture(uint32_t index, const Texture &texture,
                               const Sampler &sampler);

  void setVertexReadonlyStorageTexture(std::string_view name,
                                       const Texture &texture);
  void setVertexReadonlyStorageTexture(uint32_t index, const Texture &texture);

  void setVertexReadonlyStorageBuffer(std::string_view name,
                                      const Buffer &buffer);
  void setVertexReadonlyStorageBuffer(uint32_t index, const Buffer &buffer);

  void setVertexReadWriteStorageTexture(std::string_view name,
                                        const Texture &texture);
  void setVertexReadWriteStorageTexture(uint32_t index, const Texture &texture);

  void setVertexReadWriteStorageBuffer(std::string_view name,
                                       const Buffer &buffer);
  void setVertexReadWriteStorageBuffer(uint32_t index, const Buffer &buffer);

  void pushVertexUniformData(std::string_view name, const void *data,
                             uint32_t length);
  void pushVertexUniformData(uint32_t index, const void *data, uint32_t length);

  // Fragment bindings
  void setFragmentSampledTexture(std::string_view name, const Texture &texture,
                                 const Sampler &sampler);
  void setFragmentSampledTexture(uint32_t index, const Texture &texture,
                                 const Sampler &sampler);

  void setFragmentReadonlyStorageTexture(std::string_view name,
                                         const Texture &texture);
  void setFragmentReadonlyStorageTexture(uint32_t index,
                                         const Texture &texture);

  void setFragmentReadonlyStorageBuffer(std::string_view name,
                                        const Buffer &buffer);
  void setFragmentReadonlyStorageBuffer(uint32_t index, const Buffer &buffer);

  void setFragmentReadWriteStorageTexture(std::string_view name,
                                          const Texture &texture);
  void setFragmentReadWriteStorageTexture(uint32_t index,
                                          const Texture &texture);

  void setFragmentReadWriteStorageBuffer(std::string_view name,
                                         const Buffer &buffer);
  void setFragmentReadWriteStorageBuffer(uint32_t index, const Buffer &buffer);

  void pushFragmentUniformData(std::string_view name, const void *data,
                               uint32_t length);
  void pushFragmentUniformData(uint32_t index, const void *data,
                               uint32_t length);
};

class Sampler {
public:
  virtual ~Sampler();
};

/// A specific entry point and interface. You should not create multiple shaders
/// with the same source and entrypoint.
class Shader {
public:
  virtual ~Shader();

  virtual std::shared_ptr<ShaderInterface> getShaderInterface();
};

/// Essentially a block of shader code. Some formats allow multiple entry points
/// per shader so this lets you avoid creating multiple VkShaderModules or the
/// like. Also lets you store a single Slang shader source and later unpack the
/// shader you need.
class ShaderSource {
  // Internals
public:
  GAFX_UNIQUE(ShaderSource);
  ~ShaderSource();

  std::shared_ptr<Shader> createShader(const ShaderDescriptor &desc);
};

class Texture {
public:
  virtual ~Texture();
};

/// Used for buffers that are exclusively upload or download. They live on the
/// host. These are always cycled, meaning you can always use it safely across
/// command buffers.
class TransferBuffer {
public:
  virtual ~TransferBuffer();

  virtual void *map(bool cycle);
  virtual void unmap();
};

// Global functions

} // namespace Gafx

#undef GAFX_ENABLE_ENUM_BITMASK
#undef GAFX_UNIQUE
