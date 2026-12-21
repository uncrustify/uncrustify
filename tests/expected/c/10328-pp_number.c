#define CRC(crc) 0x ## crc
#define SHA1(sha) 0x ## sha

/* hexadecimal digits without 0x, not valid octal or binary numbers */
unsigned a = CRC(0140930e);
unsigned b = CRC(0b12c3d4);
unsigned c = CRC(00907713);
unsigned d = SHA1(09ff);
unsigned e = SHA1(0b9a);

/* invalid octal and binary numbers */
unsigned f = 0779 + 0779u + 08 + 09ULL + 0b2 + 0b12;

/* valid numbers */
unsigned g = 017 + 0b101 + 0x1fUL + 0x1e + 01'7 + 0b1'0;
double h = 1.5e-3f + 0.5 + 01.5e+3 + 08.5 + 0x1.8p+3;
