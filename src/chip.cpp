#include <iostream>
#include <cstdlib>
#include <bits/stdc++.h>
#include "chip.h"

word& REGISTERS::at(int i)
{
  if (i >= 0 && i < static_cast<int>(this->regs.size()))
    return this->regs[static_cast<size_t>(i)];

  std::cerr << "\n[ERROR] Invalid Register Address:  " << i;
  exit(EXIT_FAILURE);
}
halfword& MEMORY::at(word i)
{
  if (i < this->addrs.size()) return this->addrs[i];
  std::cerr << "\n[ERROR] Invalid Memory Address:  " << i;
  exit(EXIT_FAILURE);
}

void chip::writeReg(REGISTER_INDEX reg, word value)
{
  if(reg == rr) return;
  this->regs.at(static_cast<int>(reg)) = value;
}

word chip::readReg(REGISTER_INDEX reg)
{
  if(reg == rr) regs.at(rr) = rand() % 0xffffffff;
  return this->regs.at(static_cast<int>(reg));
}

void chip::tick() {this->mem.at(0)++;}

SYSCALL_RESULT chip::syscall()
{
  const word code = this->regs.at(r0);

  switch (code)
  {
  case CEASE_PROGRAM:
    {
      std::cout << "\n Program Finished\n";
      return SYSCALL_RESULT::HALT;
    }

  case SAVE_MEMORY:
  {
    halfword value = readReg(r1); // reads only the 2 ls bytes from the r1 reg
    word addr = readReg(r2);
    this->mem.at(addr) = value;
    break;
  }
  case WRITE_TILE:
  {
    const size_t baseAddr = readReg(r1);
    constexpr size_t tileWidth = 8;
    constexpr size_t tileHeight = 8;
    constexpr size_t screenWidth = 128;
    constexpr size_t lastPixelOffset =
        (tileHeight - 1) * screenWidth + (tileWidth - 1);
    if (baseAddr > this->mem.addrs.size() - lastPixelOffset - 1)
      return SYSCALL_RESULT::ERROR;

    const halfword color = static_cast<halfword>(readReg(r6));
    constexpr halfword background = 0xff00;

    for (size_t pixel = 0; pixel < tileWidth * tileHeight; ++pixel)
    {
      const auto dataReg = static_cast<REGISTER_INDEX>(
          static_cast<int>(r2) + static_cast<int>(pixel / 16));
      const word bits = readReg(dataReg);
      const size_t bitIndex = 15 - (pixel % 16);
      const bool isSet = ((bits >> bitIndex) & 1u) != 0;
      const size_t pixelAddr = baseAddr + (pixel / tileWidth) * screenWidth + (pixel % tileWidth);
      if(isSet) this->mem.at(static_cast<word>(pixelAddr)) = color;
    }
    break;
  }
  case MEMSET:
  {
    word addr = readReg(r1);
    word endaddr = readReg(r2);
    if (addr > endaddr || endaddr > this->mem.addrs.size())
      return SYSCALL_RESULT::ERROR;

    const halfword value = static_cast<halfword>(readReg(r3));
    for (word i = addr; i < endaddr; ++i)
      this->mem.at(i) = value;
    break;
  }
  case READ_MEMORY:
  {
    word addr = readReg(r2);
    this->regs.at(r1) = this->mem.at(addr);
    break;
  }

  case AND:
  {
    this->regs.at(r1) = this->regs.at(r2) & this->regs.at(r3);
    break;
  }
  case OR:
  {
    this->regs.at(r1) = this->regs.at(r2) | this->regs.at(r3);
    break;
  }
  case XOR:
  {
    this->regs.at(r1) = this->regs.at(r2) ^ this->regs.at(r3);
    break;
  }
  case NOT:
  {
    this->regs.at(r1) = ~this->regs.at(r2);
    break;
  }

  case SHIFT_L:
  {
    word shift = this->regs.at(r3);
    if (shift >= sizeof(word) * 8)
    {
      std::cerr << "\n[ERROR] Left shift amount must be less than "
                << sizeof(word) * 8 << '\n';
      return SYSCALL_RESULT::ERROR;
    }
    this->regs.at(r1) = this->regs.at(r2) << shift;
    break;
  }
  case SHIFT_R:
  {
    word shift = this->regs.at(r3);
    if (shift >= sizeof(word) * 8)
    {
      std::cerr << "\n[ERROR] Right shift amount must be less than "
                << sizeof(word) * 8 << '\n';
      return SYSCALL_RESULT::ERROR;
    }
    this->regs.at(r1) = this->regs.at(r2) >> shift;
    break;
  }


  case PRINT_INT:
  {
    std::cout << readReg(r1) << std::flush;
    break;
  }
  case PRINT_CHAR:
  {
    std::cout << static_cast<char>(readReg(r1) & 0xff) << std::flush;
    break;
  }
  default:
    std::cerr << "\n[ERROR] Invalid syscall code: "
              << this->regs.at(r0) << '\n';
    return SYSCALL_RESULT::ERROR;
  }
  return SYSCALL_RESULT::CONTINUE;
}