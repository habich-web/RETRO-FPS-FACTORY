#include "game_factory.hpp"
#include "sector_controls.hpp"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " << #x << std::endl; return 1; } } while (0)

namespace {
bool checkedFileSize(const std::filesystem::path& path, std::uintmax_t minimum,
                     const char* label) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) {
        std::cerr << "FAIL filesystem::file_size(" << label << "): "
                  << ec.message() << " [" << path.string() << "]" << std::endl;
        return false;
    }
    if (size <= minimum) {
        std::cerr << "FAIL file too small: " << label << " size=" << size
                  << " expected > " << minimum << " [" << path.string() << "]" << std::endl;
        return false;
    }
    return true;
}
}

int main() {
    try {
        std::cerr << "STAGE 1/5: deterministic procedural profiles (200 seeds)" << std::endl;
        std::set<std::string> identities;
        std::set<uint32_t> levels;
        for (uint32_t seed = 1; seed <= 200; ++seed) {
            auto a = factory::generate(seed), b = factory::generate(seed);
            CHECK(factory::manifest(a) == factory::manifest(b));
            CHECK(a.levelSeed == b.levelSeed);
            CHECK(a.levelSeed != seed);
            identities.insert(a.title + "/" + a.theme);
            levels.insert(a.levelSeed);
            auto g = sector::newGame(a.levelSeed);
            factory::apply(g, a);
            CHECK(g.factorySeed == seed);
            CHECK(g.factoryTitle == a.title);
            CHECK(g.ammo == a.ammoStart);
            CHECK(sector::structurallyConnected(g));
            CHECK(g.doors.size() >= 2);
            CHECK(sector::locate(g.world, g.world.goal) >= 0);
            CHECK(sector::locate(g.world, g.player) >= 0);
            for (const auto& enemy : g.actors) {
                if (enemy.type == sector::ActorType::Enemy)
                    CHECK(enemy.health == a.enemyHealth[int(enemy.kind)]);
            }
        }
        CHECK(identities.size() > 100);
        CHECK(levels.size() == 200);

        std::cerr << "STAGE 2/5: camera-relative movement and mouse yaw" << std::endl;
        for (int i = 0; i < 3600; ++i) {
            double yaw = i * 6.283185307179586 / 3600.;
            sector::MoveKeys right{false, false, false, true};
            sector::MoveKeys left{false, false, true, false};
            auto r = sector::movementVector(yaw, right), l = sector::movementVector(yaw, left);
            CHECK(sector::len2(r + l) < 1e-9);
            CHECK(sector::mouseYawDelta(10, .0025) < 0);
            CHECK(sector::mouseYawDelta(-10, .0025) > 0);
        }

        std::cerr << "STAGE 3/5: choose isolated temporary export directory" << std::endl;
        namespace fs = std::filesystem;
        std::error_code ec;
        const auto tempRoot = fs::temp_directory_path(ec);
        if (ec) {
            std::cerr << "FAIL temp_directory_path: " << ec.message() << std::endl;
            return 1;
        }
        const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto dir = tempRoot / ("rff_factory_1337_test_" + std::to_string(nonce));
        fs::remove_all(dir, ec);
        if (ec) {
            std::cerr << "FAIL initial remove_all: " << ec.message() << " [" << dir.string() << "]" << std::endl;
            return 1;
        }

        std::cerr << "STAGE 4/5: export manifest, textures and ambience" << std::endl;
        auto profile = factory::generate(1337);
        CHECK(factory::exportGame(profile, dir.string()));
        std::ifstream manifest(dir / "game.rff", std::ios::binary);
        CHECK(bool(manifest));
        std::string contents((std::istreambuf_iterator<char>(manifest)), {});
        CHECK(contents == factory::manifest(profile));
        CHECK(checkedFileSize(dir / "assets" / "texture0.ppm", 10000, "texture0.ppm"));
        CHECK(checkedFileSize(dir / "assets" / "texture1.ppm", 10000, "texture1.ppm"));
        CHECK(checkedFileSize(dir / "assets" / "texture2.ppm", 10000, "texture2.ppm"));
        const auto wav = dir / "assets" / "ambience.wav";
        const auto wavSize = fs::file_size(wav, ec);
        if (ec) {
            std::cerr << "FAIL filesystem::file_size(ambience.wav): " << ec.message()
                      << " [" << wav.string() << "]" << std::endl;
            return 1;
        }
        CHECK(wavSize == 44 + 22050 * 2 * 2);

        std::cerr << "STAGE 5/5: cleanup exported files" << std::endl;
        manifest.close();
        fs::remove_all(dir, ec);
        if (ec) {
            std::cerr << "WARN cleanup failed: " << ec.message() << " [" << dir.string() << "]" << std::endl;
        }
        std::cout << "PASS: 200 seeds, identities, export assets, geometry, controls" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: uncaught standard exception in sector_factory_tests: " << e.what() << std::endl;
        return 2;
    } catch (...) {
        std::cerr << "FAIL: unknown exception in sector_factory_tests" << std::endl;
        return 3;
    }
}
