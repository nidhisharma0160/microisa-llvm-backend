#ifndef MICROISA_MIR_REGISTER_H
#define MICROISA_MIR_REGISTER_H

#include <cstddef>
#include <cstdint>
#include <functional>

namespace microisa {

/// A register reference: NoReg (0), a physical register (the tablegen register
/// id, always < VirtualBit), or a virtual register (VirtualBit | index).
class Register {
  unsigned Id = 0;

public:
  static constexpr unsigned VirtualBit = 1u << 31;

  constexpr Register() = default;
  constexpr explicit Register(unsigned RawId) : Id(RawId) {}

  static constexpr Register physical(unsigned PhysReg) { return Register(PhysReg); }
  static constexpr Register virtual_(unsigned Index) {
    return Register(VirtualBit | Index);
  }

  constexpr unsigned raw() const { return Id; }
  constexpr bool isValid() const { return Id != 0; }
  constexpr bool isVirtual() const { return (Id & VirtualBit) != 0; }
  constexpr bool isPhysical() const { return Id != 0 && (Id & VirtualBit) == 0; }

  /// Only meaningful when isVirtual().
  constexpr unsigned virtualIndex() const { return Id & ~VirtualBit; }
  /// Only meaningful when isPhysical().
  constexpr unsigned physicalId() const { return Id; }

  constexpr bool operator==(Register O) const { return Id == O.Id; }
  constexpr bool operator!=(Register O) const { return Id != O.Id; }
  constexpr bool operator<(Register O) const { return Id < O.Id; }
};

inline constexpr Register NoRegister{};

} // namespace microisa

namespace std {
template <> struct hash<microisa::Register> {
  size_t operator()(microisa::Register R) const noexcept {
    return hash<unsigned>()(R.raw());
  }
};
} // namespace std

#endif
