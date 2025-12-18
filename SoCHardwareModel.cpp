#include <cstdint>
#include <iostream>
#include <vector>
#include <map>
#include <functional>
#include <stdexcept>
using namespace std;

/*
 * =========================
 * Base MMIO Device
 * =========================
 */
class MMIODevice {
public:
    virtual uint32_t read(uint32_t offset) = 0;
    virtual void write(uint32_t offset, uint32_t data) = 0;
    virtual ~MMIODevice() = default;
};

/*
 * =========================
 * Memory Devices (word-addressed)
 * =========================
 */
class Memory : public MMIODevice {
protected:
    vector<uint32_t> mem;

public:
    explicit Memory(size_t words) : mem(words, 0) {}

    uint32_t read(uint32_t offset) override {
        if (offset >= mem.size())
            throw out_of_range("Memory read OOB");
        return mem[offset];
    }

    void write(uint32_t offset, uint32_t data) override {
        if (offset >= mem.size())
            throw out_of_range("Memory write OOB");
        mem[offset] = data;
    }
};

class ROM : public Memory {
public:
    explicit ROM(size_t words) : Memory(words) {}

    void write(uint32_t, uint32_t) override {
        throw runtime_error("Write to ROM not allowed");
    }
};

class Flash : public Memory { public: using Memory::Memory; };
class SRAM  : public Memory { public: using Memory::Memory; };
class DDR   : public Memory { public: using Memory::Memory; };

/*
 * =========================
 * Simple Functional Cache
 * =========================
 */
class Cache {
    map<uint32_t, uint32_t> lines;

public:
    uint32_t read(uint32_t addr, function<uint32_t()> mem_read) {
        if (lines.count(addr)) return lines[addr];
        uint32_t data = mem_read();
        lines[addr] = data;
        return data;
    }

    void write(uint32_t addr, uint32_t data, function<void()> mem_write) {
        lines[addr] = data;
        mem_write();
    }
};

/*
 * =========================
 * MMU (flat mapping)
 * =========================
 */
class MMU {
    map<uint32_t, uint32_t> table;

public:
    void map_page(uint32_t vaddr, uint32_t paddr) {
        table[vaddr] = paddr;
    }

    uint32_t translate(uint32_t vaddr) {
        if (!table.count(vaddr))
            throw runtime_error("MMU fault");
        return table[vaddr];
    }
};

/*
 * =========================
 * Bus / Interconnect
 * =========================
 */
class Bus {
    map<uint32_t, MMIODevice*> devices;

public:
    void attach(uint32_t base, MMIODevice* dev) {
        devices[base] = dev;
    }

    MMIODevice* decode(uint32_t addr, uint32_t& offset) {
        auto it = devices.upper_bound(addr);
        if (it == devices.begin())
            throw runtime_error("Invalid address");
        --it;
        offset = addr - it->first;
        return it->second;
    }

    uint32_t read(uint32_t addr) {
        uint32_t offset;
        return decode(addr, offset)->read(offset);
    }

    void write(uint32_t addr, uint32_t data) {
        uint32_t offset;
        decode(addr, offset)->write(offset, data);
    }
};

/*
 * =========================
 * Peripherals
 * =========================
 */
class UART : public MMIODevice {
public:
    uint32_t read(uint32_t) override { return 0; }
    void write(uint32_t, uint32_t data) override {
        cout << "UART TX: " << char(data) << endl;
    }
};

class GPIO : public MMIODevice {
    uint32_t state = 0;
public:
    uint32_t read(uint32_t) override { return state; }
    void write(uint32_t, uint32_t data) override {
        state = data;
        cout << "GPIO state = " << state << endl;
    }
};

class ADC : public MMIODevice {
public:
    uint32_t read(uint32_t) override {
        cout << "ADC sample read" << endl;
        return 1234;
    }
    void write(uint32_t, uint32_t) override {}
};

class DAC : public MMIODevice {
public:
    uint32_t read(uint32_t) override { return 0; }
    void write(uint32_t, uint32_t data) override {
        cout << "DAC output = " << data << endl;
    }
};

/*
 * =========================
 * CPU Core (Stage-1)
 * =========================
 */
class CPU {
    Bus& bus;
    Cache cache;
    MMU mmu;

public:
    explicit CPU(Bus& b) : bus(b) {}

    void run() {
        // Virtual → Physical mapping
        mmu.map_page(0x100, 0x80000000);

        uint32_t phys = mmu.translate(0x100);

        cache.write(phys, 42, [&]() {
            bus.write(phys, 42);
        });

        uint32_t val = cache.read(phys, [&]() {
            return bus.read(phys);
        });

        cout << "CPU read DDR value = " << val << endl;

        // Exercise peripherals
        bus.write(0x40000000, 'H');
        bus.write(0x40000000, 'i');
        bus.write(0x40001000, 0xF);
        uint32_t adc = bus.read(0x40002000);
        bus.write(0x40003000, adc);
    }
};

/*
 * =========================
 * Top-Level SoC
 * =========================
 */
int main() {
    Bus bus;

    ROM   rom(256);
    Flash flash(512);
    SRAM  sram(256);
    DDR   ddr(1024);

    UART uart;
    GPIO gpio;
    ADC adc;
    DAC dac;

    bus.attach(0x00000000, &rom);
    bus.attach(0x10000000, &flash);
    bus.attach(0x20000000, &sram);
    bus.attach(0x80000000, &ddr);
    bus.attach(0x40000000, &uart);
    bus.attach(0x40001000, &gpio);
    bus.attach(0x40002000, &adc);
    bus.attach(0x40003000, &dac);

    CPU cpu(bus);
    cpu.run();

    return 0;
}
