#define CRC(crc) 0x ## crc
#define SHA1(sha) 0x ## sha

/* hexadecimal digits without 0x, not valid octal or binary numbers */
unsigned a = CRC(0140930e);
unsigned b = CRC(0b12c3d4);
unsigned c = CRC(00907713);
unsigned d = SHA1(09ff);
unsigned e = SHA1(0b9a);

/* valid numbers */
unsigned f = 017 + 0b101 + 0x1fUL + 08;
double g = 1.5e-3f + 0.5;
