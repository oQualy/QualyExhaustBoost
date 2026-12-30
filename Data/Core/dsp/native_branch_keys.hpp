#pragma once
#include <array>
#include <cstdint>
// Exact original metadata identities, NOT proof of sound role.
namespace NativeBranch {
struct Key{unsigned length;uint64_t fingerprint;};
inline constexpr std::array<Key,36> keys={{
 {135,0x0b47a49dce412b64ull},
 {135,0x1ddc29721b017512ull},
 {135,0x23c3b4b0e09e781cull},
 {135,0x26e81a48d40aea88ull},
 {135,0x297c910a6c695e98ull},
 {135,0x4e6e191cddfe3082ull},
 {135,0x50f242e65c18ec68ull},
 {135,0x599207d437551e8eull},
 {135,0x6013a19fd5ed0ce1ull},
 {135,0x721f80cc8c9d6220ull},
 {135,0x72c5d39c5a9ddf2dull},
 {135,0x7baaca0f5987b948ull},
 {135,0x8571968199b0e270ull},
 {135,0x978540b2d74e48a2ull},
 {135,0x9ace0f0bbd6060b0ull},
 {135,0xa4b8215f93d68090ull},
 {135,0xafc8b514555963d2ull},
 {135,0xc4e2af9f284f4ce0ull},
 {135,0xd9dedcd13e904fa0ull},
 {135,0xdfeb2675af22d810ull},
 {135,0xe48cedb4a44d15d0ull},
 {135,0xea4ebc44099e4120ull},
 {135,0xebd21f36ea452070ull},
 {135,0xf664582980caff68ull},
 {135,0xfa5067f0028db3c9ull},
 {139,0x0a9691f713074c86ull},
 {139,0x3ace265a09e6c24full},
 {139,0x782f7be38a74e627ull},
 {139,0x900469bc8767a66eull},
 {139,0x983a19c4d0603b43ull},
 {139,0xa0ff1c98ece95ff1ull},
 {139,0xce267b6facfde666ull},
 {139,0xd700759a72b9475bull},
 {139,0xe085ce61f6fcf0a4ull},
 {139,0xee101c557a784d4bull},
 {139,0xef854fcddcf4a2ecull},
}};
}
