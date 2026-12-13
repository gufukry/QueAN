#include "coordinate_reader.hpp"
#include <iomanip>
#include <iostream>
#include <vector>
using namespace coordinate_recovery;
int main() {
    CoordinateCache cache;
    EntityRecord fresh;
    fresh.id = 0x10010000;
    fresh.active_tag = 1;
    fresh.position_valid = fresh.bones_valid = 1;
    fresh.cached_scalar = 1234;
    fresh.scalar_valid = 1;
    fresh.position = {1000.0f, 2000.0f, 300.0f};
    for (auto& bone : fresh.bones) bone = {1000.0f, 2000.0f, 380.0f};
    auto run = [&](const char* label, EntityRecord frame, std::int64_t time) {
        filter_coordinates(cache, 1, &frame, 1, 0x10020000,
                           {0.0f, 0.0f, 0.0f}, 1, time);
        std::cout << label << ": position_valid=" << unsigned(frame.position_valid)
                  << " bones_valid=" << unsigned(frame.bones_valid)
                  << " xyz=(" << frame.position.x << ", " << frame.position.y
                  << ", " << frame.position.z << ")\n";
    };
    run("good frame", fresh, 1000000000);
    EntityRecord missing = fresh;
    missing.position_valid = missing.bones_valid = 0;
    missing.bones = {};
    run("missing at 100 ms", missing, 1100000000);
    run("missing at 130 ms", missing, 1130000000);
}
