#include <assert.h>
#include <stdio.h>
#include "can_frames.h"

static void test_status(void)
{
    can_frame_simple_t f;

    can_build_status(&f, 3456, 87, 62, 112,
                     true, true, true, false, true,
                     MAPA_SPORT, 23);

    assert(f.id == 0x100);
    assert(f.dlc == 8);
    assert(f.data[0] == (3456 & 0xFF));
    assert(f.data[1] == ((3456 >> 8) & 0xFF));
    assert(f.data[2] == 87);
    assert(f.data[3] == 62);
    assert(f.data[4] == 152); /* 112 + 40 */
    assert((f.data[5] & 0x1F) == 0x17);
    assert(f.data[6] == MAPA_SPORT);
    assert(f.data[7] == 23);

    printf("[OK] frame 0x100\n");
}

static void test_command(void)
{
    can_frame_simple_t f;
    bool cut;
    uint8_t cruise;

    can_build_panel_cmd(&f, true, 60, 9);

    assert(f.id == 0x300);
    assert(f.dlc == 3);
    assert(can_parse_panel_cmd(&f, &cut, &cruise));
    assert(cut);
    assert(cruise == 60);

    printf("[OK] frame 0x300\n");
}

static void test_invalid(void)
{
    can_frame_simple_t f = {0};
    bool cut;
    uint8_t cruise;

    f.id = 0x200;
    f.dlc = 2;

    assert(!can_parse_panel_cmd(&f, &cut, &cruise));
    printf("[OK] rejeicao de frame CAN invalido\n");
}

int main(void)
{
    printf("=== TESTES CAN PCM ===\n");
    test_status();
    test_command();
    test_invalid();
    printf("=== TODOS OS TESTES CAN PASSARAM ===\n");
    return 0;
}
