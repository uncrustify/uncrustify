/* the second row is longer than the first one */
const unsigned char messages[][8] =
{
	{0xD9, 0x00},
	{0xDB, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};

/* the commas before the comments have no column, the numbers are aligned to the brace */
int comments[][2] =
{
	{   1, /* x */ 2 },
	{ 333, /* x */ 4 },
};

/* the second run must not change this */
int longer[][3] =
{
	{ 1,  2 },
	{ 3,4, 55 },
};

int even[][3] =
{
	{    1, -200, 0x10 },
	{ 3000,    4,    1 },
};
