#include "store_system.h"

#include <iostream>
#include <windows.h>
#include <clocale>

using namespace std;
using namespace Store;

int main()
{
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    setlocale(LC_ALL, ".UTF8");

    try
    {
        StoreSystem& application = StoreSystem::getInstance();
        application.run();
    }
    catch (const StoreException& e)
    {
        cerr << "\nОшибка приложения: " << e.what() << '\n';
        return 1;
    }
    catch (const exception& e)
    {
        cerr << "\nКритическая ошибка: " << e.what() << '\n';
        return 2;
    }
    catch (...)
    {
        cerr << "\nПроизошла неизвестная ошибка.\n";
        return 3;
    }

    return 0;
}