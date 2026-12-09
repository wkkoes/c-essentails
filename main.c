#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <assert.h>

void register_set(uint32_t *reg, uint8_t bit)
{
    if (reg == NULL || bit > 31)
    {
        return;
    }

    *reg |= (1U << bit); // without U, we'll get undefined behaviour
}

void register_clear(uint32_t *reg, uint8_t bit)
{
    if (reg == NULL || bit > 31)
    {
        return;
    }

    *reg &= ~(1U << bit);
}

void register_toggle(uint32_t *reg, uint8_t bit)
{
    if (reg == NULL || bit > 31)
    {
        return;
    }

    *reg ^= (1U << bit); // 1101 XOR 1000 = 0101 [Example for bit = 3]
}

bool register_read(const uint32_t *reg, uint8_t bit)
{
    if (reg == NULL || bit > 31)
    {
        return false;
    }

    return ((*reg >> bit) & 1U) != 0U;
}

// bitfields
static uint32_t make_mask(uint8_t width)
{
    if (width == 32)
    {
        return 0xFFFFFFFFU;
    }
    else
    {
        return (1U << width) - 1U;
    }
}

void register_write_field(uint32_t *reg, uint8_t pos, uint8_t width, uint32_t value)
{
    if (reg == NULL || width == 0 || pos + width > 32)
    {
        return;
    }

    uint32_t mask = make_mask(width);

    // clear target bits
    *reg &= ~(mask << pos);

    // set value bits
    *reg |= ((value & mask) << pos);
}

uint32_t register_read_field(const uint32_t *reg, uint8_t pos, uint8_t width)
{
    if (reg == NULL || width == 0 || pos + width > 32)
    {
        return 0U;
    }

    uint32_t mask = make_mask(width);

    return (*reg >> pos) & mask;
}

int main(void)
{
    // functions Tests
    uint32_t my_reg = 0;

    // register_set test
    // boundary values
    register_set(&my_reg, 0);
    assert(my_reg == 0x00000001U);
    assert(register_read(&my_reg, 0) == true);

    register_set(&my_reg, 31);
    assert(my_reg == 0x80000001U);
    assert(register_read(&my_reg, 31) == true);

    // register_clear test
    register_clear(&my_reg, 0);
    assert(my_reg == 0x80000000U);
    assert(register_read(&my_reg, 0) == false);

    // register_toggle test
    register_toggle(&my_reg, 0);
    assert(my_reg == 0x80000001U);
    assert(register_read(&my_reg, 0) == true);

    register_toggle(&my_reg, 0);
    assert(my_reg == 0x80000000U);
    assert(register_read(&my_reg, 0) == false);

    // invalid register arguments
    register_set(&my_reg, 32);
    assert(my_reg == 0x80000000U);

    register_set(NULL, 5);
    register_clear(NULL, 0);
    register_toggle(NULL, 0);
    assert(my_reg == 0x80000000U);
    assert(register_read(NULL, 5) == false);

    // bitfield functions tests
    register_write_field(&my_reg, 4, 3, 1);
    assert(my_reg == 0x80000010U);
    assert(register_read_field(&my_reg, 4, 3) == 1U);

    register_write_field(&my_reg, 4, 3, 0);
    assert(my_reg == 0x80000000U);
    assert(register_read_field(&my_reg, 4, 3) == 0U);

    // boundary values
    register_write_field(&my_reg, 0, 1, 1);
    assert(my_reg == 0x80000001U);
    assert(register_read_field(&my_reg, 0, 1) == 1U);

    register_write_field(&my_reg, 28, 4, 0xAU);
    assert(my_reg == 0xA0000001U);
    assert(register_read_field(&my_reg, 31, 1) == 1U);

    // whole register
    register_write_field(&my_reg, 0, 32, 0xABCD1234U);
    assert(my_reg == 0xABCD1234U);
    assert(register_read_field(&my_reg, 0, 1) == 0U);
    assert(register_read_field(&my_reg, 0, 32) == 0xABCD1234U);

    // invalid arguments
    register_write_field(NULL, 3, 4, 5);
    assert(my_reg == 0xABCD1234U);
    assert(register_read_field(&my_reg, 0, 3) == 4U);

    register_write_field(&my_reg, 4, 0, 1);
    assert(my_reg == 0xABCD1234U);
    assert(register_read_field(&my_reg, 28, 4) == 0xAU);

    register_write_field(&my_reg, 31, 8, 0);
    assert(my_reg == 0xABCD1234U);
    assert(register_read_field(&my_reg, 24, 4) == 0xBU);

    // overwrite and neighbor isolation test
    my_reg = 0x00000088U; // 1[000] 1000

    register_write_field(&my_reg, 4, 3, 5); // 1[101] 1000
    assert(my_reg == 0x000000D8U);
    assert(register_read_field(&my_reg, 0, 8) == 0xD8U);

    register_write_field(&my_reg, 4, 3, 2); // 1[010] 1000
    assert(my_reg == 0x000000A8U);
    assert(register_read_field(&my_reg, 0, 8) == 0xA8U);

    // value overflow
    my_reg = 0;
    register_write_field(&my_reg, 4, 3, 0xFFU); // 0xFF clipped to 3 bits
    assert(my_reg == 0x00000070U);
    assert(register_read_field(&my_reg, 4, 4) == 7U);

    // register_read_field invalid arguments
    assert(register_read_field(NULL, 4, 3) == 0U);
    assert(register_read_field(&my_reg, 4, 0) == 0U);
    assert(register_read_field(&my_reg, 0, 8) == 0x70U);
    assert(register_read_field(&my_reg, 30, 4) == 0U);

    printf("Tests done\n");
    return 0;
}