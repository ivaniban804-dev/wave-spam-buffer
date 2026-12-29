#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "../InputBuffer.hpp"

using namespace geode::prelude;

class $modify(WSBPlayLayer, PlayLayer) {
    void resetLevel() {
        InputBuffer::get().reset();
        PlayLayer::resetLevel();
    }
};
