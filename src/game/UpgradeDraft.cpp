#include "game/UpgradeDraft.h"

void UpgradeDraft::prepare() {
    if (!waves.choices() || active()) return;
    options = upgrades::draw(rng,[&](upgrades::Kind kind) {
        if (kind >= upgrades::Heal) return player.canApply(kind);
        return std::any_of(towers.begin(),towers.end(),[&](const auto& t) {
            return t->local().available(kind);
        });
    });
    // If every possible effect is capped, never trap the player in an empty draft.
    if (options.empty()) while (waves.choices()) waves.resolveChoice();
}

bool UpgradeDraft::choose(std::size_t index) {
    if (target || index >= options.size()) return false;
    auto card = options[index];
    if (card.local()) target = card;
    else {
        if (!player.apply(card)) return false;
        finish();
    }
    return true;
}

bool UpgradeDraft::eligible(const Tower& tower) const {
    return target && tower.local().available(target->kind);
}

bool UpgradeDraft::assign(Tower& tower) {
    if (!eligible(tower) || !tower.apply(*target)) return false;
    finish();
    return true;
}

void UpgradeDraft::finish() {
    target.reset();
    options.clear();
    waves.resolveChoice();
    prepare();
}
