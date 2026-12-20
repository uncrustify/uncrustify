#define ALIGNED(x) __attribute__((__aligned__(x)))

typedef struct packet {
	int count;
	char fixed[16] ALIGNED(16);
	char payload[] ALIGNED(16);
} packet_t;

int process(packet_t *packet);
