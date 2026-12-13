#include "../coordinate_projection.hpp"
#include <iostream>
#include <stdexcept>
using namespace coordinate_recovery;
using namespace coordinate_recovery::projection;
template<class T> T read() {
    T result{};
    if (!std::cin.read(reinterpret_cast<char*>(&result), sizeof(result)))
        throw std::runtime_error("truncated input");
    return result;
}
template<class T> void write(const T& value) {
    std::cout.write(reinterpret_cast<const char*>(&value), sizeof(value));
}
int main() {
    try {
        auto count = read<std::uint32_t>();
        while (count--) {
            const auto kind = read<std::uint8_t>();
            const auto matrix = read<Matrix>();
            const auto position = read<Vec3>();
            const auto w = read<float>();
            const auto half_width = read<float>(), half_height = read<float>();
            if (kind == 0) {
                write(project_with_w(matrix, position, w, half_width, half_height));
            } else if (kind == 1) {
                write(clip_w(matrix, position));
            } else if (kind == 2) {
                EntityRecord entity{};
                entity.position = position;
                entity.position_valid = entity.bones_valid = 1;
                entity.bones = read<Bones>();
                ProjectedEntity output{};
                const auto ok = std::uint8_t(project_entity(matrix, entity,
                        half_width, half_height, output));
                write(ok);
                if (ok) {
                    write(output.bones);
                    write(output.clip_depth);
                    write(output.center_x); write(output.foot_y); write(output.top_y);
                    write(output.box_left); write(output.box_top);
                    write(output.box_bottom); write(output.box_width);
                }
            } else throw std::runtime_error("invalid operation");
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n'; return 1;
    }
    return !std::cout;
}
