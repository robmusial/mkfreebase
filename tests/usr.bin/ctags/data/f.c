#define	MAX	10
struct point { int x, y; };
typedef int count_t;
static int
helper(int a)
{
	return (a + MAX);
}

int
main(void)
{
	return (helper(1));
}
