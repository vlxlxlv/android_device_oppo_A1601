// Legacy GraphicBuffer constructors, following the Hermes mtkui shim.
#include <new>
#include <ui/GraphicBuffer.h>

// Keep the vendor camera allocation fix in sync with the platform object.
static_assert(sizeof(android::GraphicBuffer) == 160, "Update the camera allocation fix");

extern "C" void legacy_graphic_buffer(android::GraphicBuffer*, uint32_t,
        uint32_t, int, uint32_t) __asm__("_ZN7android13GraphicBufferC1Ejjij");
extern "C" void legacy_graphic_buffer(android::GraphicBuffer* self,
        uint32_t width, uint32_t height, int format, uint32_t usage) {
    new (self) android::GraphicBuffer(width, height, format, usage, "<Unknown>");
}

extern "C" void legacy_graphic_buffer_handle(android::GraphicBuffer*, uint32_t,
        uint32_t, int, uint32_t, uint32_t, native_handle_t*, bool)
        __asm__("_ZN7android13GraphicBufferC1EjjijjP13native_handleb");
extern "C" void legacy_graphic_buffer_handle(android::GraphicBuffer* self,
        uint32_t width, uint32_t height, int format, uint32_t usage,
        uint32_t stride, native_handle_t* handle, bool own) {
    new (self) android::GraphicBuffer(width, height, format, 1, usage, stride, handle, own);
}

// Hermes libshim_mmsdk compatibility for the effect HAL's queue imports.
#include <gui/BufferQueue.h>
#include <gui/BufferItemConsumer.h>
#include <gui/SurfaceComposerClient.h>

android::sp<android::IBinder> legacy_get_builtin_display(int32_t)
        __asm__("_ZN7android21SurfaceComposerClient17getBuiltInDisplayEi");
android::sp<android::IBinder> legacy_get_builtin_display(int32_t displayId) {
    if (displayId == 0) {
        return android::SurfaceComposerClient::getInternalDisplayToken();
    }
    if (displayId == 1) {
        const auto internalId = android::SurfaceComposerClient::getInternalDisplayId();
        for (auto id : android::SurfaceComposerClient::getPhysicalDisplayIds()) {
            if (!internalId || id != *internalId) {
                return android::SurfaceComposerClient::getPhysicalDisplayToken(id);
            }
        }
    }
    return nullptr;
}

extern "C" void legacy_buffer_queue(
        android::sp<android::IGraphicBufferProducer>*,
        android::sp<android::IGraphicBufferConsumer>*, const void*)
        __asm__("_ZN7android11BufferQueue17createBufferQueueEPNS_2spINS_22IGraphicBufferProducerEEEPNS1_INS_22IGraphicBufferConsumerEEERKNS1_INS_19IGraphicBufferAllocEEE");
extern "C" void legacy_buffer_queue(
        android::sp<android::IGraphicBufferProducer>* producer,
        android::sp<android::IGraphicBufferConsumer>* consumer, const void*) {
    android::BufferQueue::createBufferQueue(producer, consumer, false);
}

extern "C" void legacy_buffer_from_window(android::GraphicBuffer*,
        ANativeWindowBuffer*, bool)
        __asm__("_ZN7android13GraphicBufferC1EP19ANativeWindowBufferb");
extern "C" void legacy_buffer_from_window(android::GraphicBuffer* self,
        ANativeWindowBuffer* buffer, bool own) {
    new (self) android::GraphicBuffer(buffer->handle,
            own ? android::GraphicBuffer::TAKE_HANDLE : android::GraphicBuffer::WRAP_HANDLE,
            buffer->width, buffer->height, buffer->format, 1,
            static_cast<uint64_t>(static_cast<uint32_t>(buffer->usage_deprecated)), buffer->stride);
}

extern "C" void legacy_buffer_item_consumer(android::BufferItemConsumer*,
        const android::sp<android::IGraphicBufferConsumer>&, uint32_t, int, bool)
        __asm__("_ZN7android18BufferItemConsumerC1ERKNS_2spINS_22IGraphicBufferConsumerEEEjib");
extern "C" void legacy_buffer_item_consumer(android::BufferItemConsumer* self,
        const android::sp<android::IGraphicBufferConsumer>& consumer,
        uint32_t usage, int count, bool controlled) {
    new (self) android::BufferItemConsumer(consumer, static_cast<uint64_t>(usage), count, controlled);
}

#include <ui/GraphicBufferMapper.h>
extern "C" int legacy_mapper_lock(android::GraphicBufferMapper*, buffer_handle_t,
        int, const android::Rect&, void**)
        __asm__("_ZN7android19GraphicBufferMapper4lockEPK13native_handleiRKNS_4RectEPPv");
extern "C" int legacy_mapper_lock(android::GraphicBufferMapper* self,
        buffer_handle_t handle, int usage, const android::Rect& bounds, void** data) {
    return self->lock(handle, static_cast<uint32_t>(usage), bounds, data);
}

extern "C" int legacy_mapper_lock_unsigned(android::GraphicBufferMapper*, buffer_handle_t,
        uint32_t, const android::Rect&, void**)
        __asm__("_ZN7android19GraphicBufferMapper4lockEPK13native_handlejRKNS_4RectEPPv");
extern "C" int legacy_mapper_lock_unsigned(android::GraphicBufferMapper* self,
        buffer_handle_t handle, uint32_t usage, const android::Rect& bounds, void** data) {
    return self->lock(handle, usage, bounds, data);
}

extern "C" int legacy_graphic_buffer_lock(android::GraphicBuffer*, uint32_t, void**)
        __asm__("_ZN7android13GraphicBuffer4lockEjPPv");
extern "C" int legacy_graphic_buffer_lock(android::GraphicBuffer* self,
        uint32_t usage, void** data) {
    return self->lock(usage, data);
}

extern "C" void legacy_buffer_item_name(android::BufferItemConsumer*, const android::String8&)
        __asm__("_ZN7android18BufferItemConsumer7setNameERKNS_7String8E");
extern "C" void legacy_buffer_item_name(android::BufferItemConsumer* self,
        const android::String8& name) {
    self->setName(name);
}

#include <utils/String16.h>
extern "C" void legacy_string16_ctor(android::String16*, const uint16_t*, size_t)
        __asm__("_ZN7android8String16C1EPKtj");
extern "C" void legacy_string16_ctor(android::String16* self,
        const uint16_t* str, size_t len) {
    new (self) android::String16(reinterpret_cast<const char16_t*>(str), len);
}

extern "C" int legacy_string16_set_to(android::String16*, const uint16_t*, size_t)
        __asm__("_ZN7android8String165setToEPKtj");
extern "C" int legacy_string16_set_to(android::String16* self,
        const uint16_t* str, size_t len) {
    return self->setTo(reinterpret_cast<const char16_t*>(str), len);
}

#include <gui/BufferItem.h>
extern "C" void legacy_buffer_item_ctor(android::BufferItem*)
        __asm__("_ZN7android22IGraphicBufferConsumer10BufferItemC1Ev");
extern "C" void legacy_buffer_item_ctor(android::BufferItem* self) {
    new (self) android::BufferItem();
}

extern "C" android::status_t legacy_bic_acquire_buffer(
        android::BufferItemConsumer*, android::BufferItem*, nsecs_t, bool)
        __asm__("_ZN7android18BufferItemConsumer13acquireBufferEPNS_22IGraphicBufferConsumer10BufferItemExb");
extern "C" android::status_t legacy_bic_acquire_buffer(
        android::BufferItemConsumer* self, android::BufferItem* item,
        nsecs_t presentWhen, bool waitForFence) {
    return self->acquireBuffer(item, presentWhen, waitForFence);
}

extern "C" android::status_t legacy_bic_release_buffer(
        android::BufferItemConsumer*, const android::BufferItem&,
        const android::sp<android::Fence>&)
        __asm__("_ZN7android18BufferItemConsumer13releaseBufferERKNS_22IGraphicBufferConsumer10BufferItemERKNS_2spINS_5FenceEEE");
extern "C" android::status_t legacy_bic_release_buffer(
        android::BufferItemConsumer* self, const android::BufferItem& item,
        const android::sp<android::Fence>& releaseFence) {
    return self->releaseBuffer(item, releaseFence);
}

extern "C" android::status_t legacy_bic_set_default_size(
        android::BufferItemConsumer*, uint32_t, uint32_t)
        __asm__("_ZN7android18BufferItemConsumer20setDefaultBufferSizeEjj");
extern "C" android::status_t legacy_bic_set_default_size(
        android::BufferItemConsumer* self, uint32_t width, uint32_t height) {
    return self->setDefaultBufferSize(width, height);
}

extern "C" android::status_t legacy_bic_set_default_format(
        android::BufferItemConsumer*, uint32_t)
        __asm__("_ZN7android18BufferItemConsumer22setDefaultBufferFormatEj");
extern "C" android::status_t legacy_bic_set_default_format(
        android::BufferItemConsumer* self, uint32_t format) {
    return self->setDefaultBufferFormat(static_cast<android::PixelFormat>(format));
}

#include <ui/Fence.h>
extern "C" void legacy_fence_dtor(android::Fence*)
        __asm__("_ZN7android5FenceD1Ev");
extern "C" void legacy_fence_dtor(android::Fence* self) {
    (void)self;
}

#include <sensor/SensorManager.h>
#include <utils/Mutex.h>
// Vendor and platform DSOs share this legacy singleton symbol. Static mutex
// storage avoids registering a second destructor for the interposed lock.
static_assert(sizeof(android::Mutex) == sizeof(pthread_mutex_t), "Legacy mutex ABI changed");
extern "C" {
pthread_mutex_t legacy_sensor_manager_lock
        __asm__("_ZN7android9SingletonINS_13SensorManagerEE5sLockE") = PTHREAD_MUTEX_INITIALIZER;
}
namespace android {
template<> SensorManager* Singleton<SensorManager>::sInstance(
        &SensorManager::getInstanceForPackage(String16("camera")));
}
extern "C" void legacy_sensor_manager_ctor(android::SensorManager*)
        __asm__("_ZN7android13SensorManagerC1Ev");
extern "C" void legacy_sensor_manager_ctor(android::SensorManager* self) {
    (void)self;
}
android::sp<android::SensorEventQueue> legacy_sensor_manager_create_queue(android::SensorManager*)
        __asm__("_ZN7android13SensorManager16createEventQueueEv");
android::sp<android::SensorEventQueue> legacy_sensor_manager_create_queue(android::SensorManager*) {
    auto& mgr = android::SensorManager::getInstanceForPackage(android::String16("camera"));
    return mgr.createEventQueue();
}

#include <utils/Timers.h>
extern "C" int legacy_mtk_omx_get_current_time(int64_t* pRealTime)
        __asm__("_ZN7android13AwesomePlayer24mtk_omx_get_current_timeEPx");
extern "C" int legacy_mtk_omx_get_current_time(int64_t* pRealTime) {
    if (pRealTime) {
        *pRealTime = systemTime(SYSTEM_TIME_MONOTONIC) / 1000LL;
    }
    return 0;
}
