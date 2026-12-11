#pragma once
#include <cstdint>
// Public, reversible internal identifier. Not an anonymity mechanism.
namespace redp_namespace {
constexpr uint64_t encode(uint32_t slot,uint32_t value) noexcept {return (uint64_t(slot)<<32)|uint64_t(value);}
constexpr uint32_t slot(uint64_t id) noexcept {return uint32_t(id>>32);}
constexpr uint32_t value(uint64_t id) noexcept {return uint32_t(id);}
}
