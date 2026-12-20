const MAXLEN = 255;
typedef string text<MAXLEN>;
struct pair {
	int	key;
	text	value;
};
enum color { RED = 0, GREEN = 1 };
program MSGPROG {
	version MSGVERS {
		int PRINT(text) = 1;
		pair LOOKUP(int) = 2;
	} = 1;
} = 0x20000099;
