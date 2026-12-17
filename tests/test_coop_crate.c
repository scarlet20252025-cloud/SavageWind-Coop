// Unit tests for crate/chest loot selection (runtime/coop/crate_sync.inc); synthetic names only.
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#include "coop/crate_sync.inc"

int main(void) {
    // wood crates keep the original behavior: only the breaker side (share=true) opens the loot watch
    assert(crate_watched("Kibako_Contain_01"));
    assert(crate_source("Kibako_Contain_01", true, true, true));
    assert(!crate_source("Kibako_Contain_01", false, true, true));
    // TBox chests (broken by Magnesis/weapons): both the breaker and the receiver watch the loot for dedupe
    assert(crate_watched("TBox_Field_Iron"));
    assert(crate_source("TBox_Field_Iron", true, true, true));
    assert(crate_source("TBox_Field_Iron", false, true, true));
    assert(crate_source("TBox_Field_Iron", true, false, true));  // TBox does not depend on CRATEFIX
    assert(!crate_source("Obj_Tree", true, true, true));
    // rupee loot actor names get through the crate/item filter
    assert(crate_item("Obj_Rupee_01", false));
    assert(crate_item("Item_Rupee", false));
    assert(crate_item("Weapon_Sword_002", false));
    assert(!crate_item("Enemy_Bokoblin", false));
    return 0;
}
