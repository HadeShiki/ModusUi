#include <ModusUi/Core/Memory/FrameAllocator.hpp>
#include <ModusUi/Core/Memory/GpuMemoryManager.hpp>
#include <ModusUi/Core/Memory/PoolAllocator.hpp>
#include <ModusUi/Core/Memory/ResourceAllocator.hpp>
#include <ModusUi/Resources/ImageLoader.hpp>

#include <doctest/doctest.h>

#include <string>

using namespace modusui;

TEST_CASE("FrameAllocator resets and reuses memory") {
    FrameAllocator allocator;
    int* a = allocator.New<int>(42);
    REQUIRE(*a == 42);
    REQUIRE(allocator.UsedBytes() > 0);
    allocator.Reset();
    REQUIRE(allocator.UsedBytes() == 0);
    int* b = allocator.New<int>(7);
    REQUIRE(*b == 7);
}

TEST_CASE("PoolAllocator recycles objects") {
    Pool<int> pool(4);
    int* one = pool.New(1);
    int* two = pool.New(2);
    REQUIRE(pool.Live() == 2);
    pool.Delete(one);
    REQUIRE(pool.Live() == 1);
    int* three = pool.New(3);
    REQUIRE(*three == 3);
    REQUIRE(*two == 2);
    pool.Delete(two);
    pool.Delete(three);
    REQUIRE(pool.Live() == 0);
}

TEST_CASE("ResourceAllocator refcounts entries") {
    ResourceAllocator resources;
    int created = 0;
    auto make = [&created]() {
        ++created;
        return new int(5);
    };
    int* first = resources.Acquire<int>(7, sizeof(int), make);
    int* again = resources.Acquire<int>(7, sizeof(int), make);
    REQUIRE(first == again);
    REQUIRE(created == 1);
    resources.Release(7);
    REQUIRE(resources.Contains(7));
    resources.Release(7);
    REQUIRE_FALSE(resources.Contains(7));
}

TEST_CASE("GpuMemoryManager defers destruction until frame is safe") {
    GpuMemoryManager manager;
    bool destroyed = false;
    const std::uint64_t id = manager.Register(1024);
    REQUIRE(manager.LiveBytesValue() == 1024);
    manager.Retire(id, 1024, 5, [&destroyed]() { destroyed = true; });
    REQUIRE(manager.LiveBytesValue() == 0);
    REQUIRE(manager.PendingCount() == 1);
    manager.Tick(4);
    REQUIRE_FALSE(destroyed);
    manager.Tick(5);
    REQUIRE(destroyed);
    REQUIRE(manager.PendingCount() == 0);
}

TEST_CASE("stb_image loads an in-memory PPM") {
    std::string ppm = "P6\n2 2\n255\n";
    const unsigned char pixels[12] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
    ppm.append(reinterpret_cast<const char*>(pixels), sizeof(pixels));
    auto image = LoadImageMemory(reinterpret_cast<const unsigned char*>(ppm.data()),
                                 static_cast<int>(ppm.size()));
    REQUIRE(image.has_value());
    REQUIRE(image->Width == 2);
    REQUIRE(image->Height == 2);
    REQUIRE(image->Rgba.size() == 16);
    REQUIRE(image->Rgba[0] == 255);
    REQUIRE(image->Rgba[3] == 255);
}
