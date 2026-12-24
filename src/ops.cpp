#include "core.h"
enum Op {
    Tas,
    Bcd,
    Mov,
    MovA,
    Movep,
    Add,
    AddA,
    AddX,
    Sub,
    SubA,
    SubX,
    Neg,
    NegX,
    Not,
    And,
    Or,
    Xor,
    Bit,
    Tst,
    Clr,
    Ext,
    Exg,
    Swap,
    Multi,
    Mul,
    Div,
    Shift,
    Lea,
    Pea,
    Jmp,
    Jsr,
    Bsr,
    Bra,
    Rts,
    Rte,
    Trap,
    Db,
    Scc,
    Cmp,
    CmpA,
    Link,
    Unlink,
    Nop
};
static bool cond(U c) {
    bool n = sr & 8, z = sr & 4, v = sr & 2, b = sr & 1;
    switch (c) {
    case 0:
        return true;
    case 1:
        return false;
    case 2:
        return !b && !z;
    case 3:
        return b || z;
    case 4:
        return !b;
    case 5:
        return b;
    case 6:
        return !z;
    case 7:
        return z;
    case 8:
        return !v;
    case 9:
        return v;
    case 10:
        return !n;
    case 11:
        return n;
    case 12:
        return n == v;
    case 13:
        return n != v;
    case 14:
        return !z && n == v;
    default:
        return z || n != v;
    }
}
template <int S> struct Val {
    static constexpr U mask = 0xffffffffu >> (32 - 8 * S), sign = mask / 2 + 1;
    static U ext(U a) { return ((a & mask) ^ sign) - sign; }
    static U rd(U a) { return S == 1 ? rb(a) : S == 2 ? rw(a) : rl(a); }
    static void wr(U a, U x) {
        if (S == 1)
            wb(a, x);
        else if (S == 2)
            ww(a, x);
        else
            wl(a, x);
    }
    U r, a;
    Val(U k, U v) : r(k), a(v) {
        if (k < 16 || k == 57 || k >= 60)
            return;
        U &p = reg[8 + (k & 7)], step = S == 1 && (k & 7) == 7 ? 2 : S;
        if (k < 24)
            a = p;
        else if (k < 32) {
            a = p;
            p += step;
        } else if (k < 40) {
            p -= step;
            a = p;
        } else if (k < 48)
            a = p + v;
        else {
            U i = reg[v >> 12 & 15];
            a = (k == 59 ? ((pc + 4 - ((pc + 4 - (v >> 16)) & 65535))) : p) + (v & 2048 ? i : U(int16_t(i))) +
                int8_t(v);
        }
    }
    U get() { return r < 16 ? reg[r] & mask : r == 60 ? a & mask : r > 60 ? sr & mask : rd(a); }
    void put(U x) {
        x &= mask;
        if (r < 16)
            reg[r] = (reg[r] & ~mask) | x;
        else if (r >= 62)
            sr = r == 62 ? ((sr & ~255) | (x & 255)) : x;
        else
            wr(a, x);
    }
    static void flags(U x) {
        x &= mask;
        sr = (sr & ~15u) | (x & sign ? 8 : 0) | (x ? 0 : 4);
    }
};
template <Op K, int S> inline U body(U modes, U ea, U eb, U next) {
    using V = Val<S>;
    constexpr U mask = V::mask, sign = V::sign;
    U a = modes & 255, b = modes >> 8 & 255, k = modes >> 16;
    if constexpr (K == Nop)
        return next;
    if constexpr (K == Rts)
        return pop();
    if constexpr (K == Rte) {
        sr = rw(reg[15]);
        reg[15] += 2;
        return pop();
    }
    if constexpr (K == Trap)
        return trap(ea, next);
    if constexpr (K == Bra)
        return cond(k) ? ea : next;
    if constexpr (K == Bsr) {
        push(next);
        return ea;
    }
    if constexpr (K == Db) {
        if (!cond(k)) {
            U t = (reg[b] - 1) & 65535;
            reg[b] = (reg[b] & 0xffff0000) | t;
            if (t != 65535)
                return ea;
        }
        return next;
    }
    if constexpr (K == Scc) {
        V(b, eb).put(cond(k) ? 255 : 0);
        return next;
    }
    if constexpr (K == Link) {
        push(reg[b]);
        reg[b] = reg[15];
        reg[15] += ea;
        return next;
    }
    if constexpr (K == Unlink) {
        reg[15] = reg[a];
        reg[a] = pop();
        return next;
    }
    if constexpr (K == Exg) {
        std::swap(reg[a], reg[b]);
        return next;
    }
    if constexpr (K == Multi) {
        U pos = b >= 24 && b < 40 ? reg[8 + (b & 7)] : V(b, eb).a;
        for (int i = 0; i < 16; ++i)
            if (ea & (1 << i)) {
                if (k)
                    reg[i] = V::ext(V::rd(pos));
                else if (b >= 32 && b < 40) {
                    pos -= S;
                    V::wr(pos, reg[15 - i]);
                    continue;
                } else
                    V::wr(pos, reg[i]);
                pos += S;
            }
        if (b >= 24 && b < 40)
            reg[8 + (b & 7)] = pos;
        return next;
    }
    if constexpr (K == Movep) {
        U pos = reg[b] + eb, x = 0;
        for (int i = 0; i < S; i++) {
            if (k)
                wb(pos + 2 * i, reg[a] >> (8 * (S - 1 - i)));
            else
                x = x * 256 + rb(pos + 2 * i);
        }
        if (!k)
            V(a, 0).put(x);
        return next;
    }
    V src(a, ea);
    if constexpr (K == Jmp || K == Jsr) {
        if (K == Jsr)
            push(next);
        return src.a;
    }
    if constexpr (K == Pea) {
        push(src.a);
        return next;
    }
    if constexpr (K == Lea) {
        reg[b] = src.a;
        return next;
    }
    U x = src.get();
    V dst(b, eb);
    if constexpr (K == MovA) {
        if (b >= 8 && b < 16)
            reg[b] = V::ext(x);
        else
            dst.put(x);
        return next;
    }
    if constexpr (K == Mov) {
        dst.put(x);
        V::flags(x);
        return next;
    }
    if constexpr (K == AddA || K == SubA) {
        reg[b] += (K == AddA ? V::ext(x) : -V::ext(x));
        return next;
    }
    if constexpr (K == Mul) {
        reg[b] = k ? U(int16_t(reg[b]) * int16_t(x)) : (reg[b] & 65535) * x;
        Val<4>::flags(reg[b]);
        return next;
    }
    if constexpr (K == Div) {
        if (!x)
            stop("divide by zero");
        int64_t n = k ? int64_t(I(reg[b])) : int64_t(reg[b]), d = k ? int64_t(int16_t(x)) : int64_t(x),
                q = n / d;
        if (q < (k ? -32768 : 0) || q > (k ? 32767 : 65535))
            sr = (sr & ~3) | 2;
        else {
            reg[b] = (U(n % d) << 16) | (q & 65535);
            V::flags(q);
        }
        return next;
    }
    U y = dst.get(), t = 0;
    if constexpr (K == Bcd) {
        auto decimal = [](U x) { return int(x / 16 * 10 + x % 16); };
        int z = decimal(y) + (k ? -1 : 1) * (decimal(x) + int(bool(sr & 16)));
        bool c = z < 0 || z >= 100;
        z = (z + 100) % 100;
        dst.put(z / 10 * 16 + z % 10);
        sr = (sr & ~31) | (c ? 17 : 0) | (z ? 0 : sr & 4) | (z >= 80 ? 8 : 0);
        return next;
    }
    if constexpr (K == Tas) {
        V::flags(y);
        dst.put(y | 128);
        return next;
    }
    if constexpr (K == Bit) {
        U bit = 1u << (x & (S * 8 - 1));
        sr = (sr & ~4) | (y & bit ? 0 : 4);
        if (k)
            dst.put(k == 1 ? y ^ bit : k == 2 ? y & ~bit : y | bit);
        return next;
    }
    if constexpr (K == Shift) {
        U count = x & 63, carry = (k / 2 == 2) ? ((sr >> 4) & 1) : 0, ov = 0;
        t = y;
        for (U i = 0; i < count; ++i) {
            U old = t;
            if (k & 1) {
                carry = !!(t & sign);
                t = t << 1 & mask;
                if (k == 5)
                    t |= (sr >> 4) & 1;
                if (k == 7)
                    t |= carry;
                if (k == 1 && ((old ^ t) & sign))
                    ov = 2;
            } else {
                carry = t & 1;
                t >>= 1;
                if (k == 0)
                    t |= old & sign;
                if (k == 4 && (sr & 16))
                    t |= sign;
                if (k == 6 && carry)
                    t |= sign;
            }
            if (k < 6)
                sr = (sr & ~16) | (carry << 4);
        }
        V::flags(t);
        sr |= carry | ov;
        dst.put(t);
        return next;
    }
    if constexpr (K == Add || K == Sub || K == Cmp || K == CmpA || K == Neg || K == NegX || K == AddX ||
                  K == SubX) {
        constexpr bool add = K == Add || K == AddX, cmp = K == Cmp || K == CmpA,
                       ex = K == AddX || K == NegX || K == SubX;
        constexpr U m = K == CmpA ? ~0u : mask, h = K == CmpA ? 0x80000000u : sign;
        if (K == CmpA) {
            y = reg[b];
            x = V::ext(x);
        }
        if (K == Neg || K == NegX) {
            x = y;
            y = 0;
        }
        U extra = ex && bool(sr & 16);
        t = (add ? y + x + extra : y - x - extra) & m;
        bool carry = add ? (t < y || (extra && t == y)) : (x > y || (extra && x == y));
        bool ov = ((add ? ~(x ^ y) : x ^ y) & (y ^ t) & h);
        sr = (sr & ~(cmp ? 15 : 31)) | (t & h ? 8 : 0) | (!t && (!ex || (sr & 4)) ? 4 : 0) | (ov ? 2 : 0) |
             (carry ? (cmp ? 1 : 17) : 0);
        if (!cmp)
            dst.put(t);
        return next;
    }
    if (K == And)
        t = x & y;
    if (K == Or)
        t = x | y;
    if (K == Xor)
        t = x ^ y;
    if (K == Not)
        t = ~y;
    if (K == Swap)
        t = (y << 16) | (y >> 16);
    if (K == Tst)
        t = y;
    if (K == Ext)
        t = S == 2 ? U(int8_t(y)) : U(int16_t(y));
    if (b < 62)
        V::flags(t);
    if (K != Tst)
        dst.put(t);
    return next;
}
#define OP(k, s)                                                                                             \
    extern "C" U k##s(U modes, U ea, U eb, U next) { return body<k, s>(modes, ea, eb, next); }
#include "../build/functions.inc"
