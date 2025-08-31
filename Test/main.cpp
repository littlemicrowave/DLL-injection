#include <iostream>
#include <windows.h>
int pidor = 200;
int main()
{
	while (pidor != 0)
	{
		pidor--;
		std::cout << pidor << "\n";
		Sleep(2000);
	}
	std::cout << "Drossel pidor";
	if(std::getchar())
	return 0;
}