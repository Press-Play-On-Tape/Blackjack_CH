#include <CHGame.h>

#include "Cookie.h"

Cookie cookie;
Game game;

static constexpr uint32_t Magic = save::magic("BLKJ");
static constexpr uint8_t Version = 1;

void Cookie::load() {

    if (save::load(Magic, Version, this->data)) return;

    this->data = Data();
    this->data.music = true;
    this->data.sfx = true;

}

void Cookie::flush() {

    if (!this->changed) return;
    this->changed = false;
    save::store(Magic, Version, this->data);

}
