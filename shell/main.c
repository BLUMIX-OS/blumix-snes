#include <snes.h>

int main(void)
{
	consoleNocashMessage("Hello World\n");

	while (1)
	{
		WaitForVBlank();
	}
	return 0;
}