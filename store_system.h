
#pragma once

#define NOMINMAX

#include "models.h"
#include "repository.h"
#include "security.h"
#include "services.h"

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <memory>
#include <algorithm>
#include <limits>
#include <conio.h>
#include <windows.h>

namespace Store
{
    using namespace std;

    class StoreSystem
    {
    private:
        Repository<UserAccount> users;
        Repository<Product> products;
        Repository<Client> clients;
        Repository<Sale> sales;

        AuthService auth;
        SaleService saleService;
        ReportService reportService;

        unique_ptr<Employee> currentUser;

        StoreSystem()
            : users("data/users.txt"),
            products("data/products.txt"),
            clients("data/clients.txt"),
            sales("data/sales.txt"),
            auth(users),
            saleService(products, clients, sales),
            reportService(products, clients, sales)
        {
            createDefaultAdmin();
        }

        StoreSystem(const StoreSystem&) = delete;
        StoreSystem& operator=(const StoreSystem&) = delete;

        void pause() const
        {
            cout << "\nНажмите Enter для продолжения...";
            cin.ignore((numeric_limits<streamsize>::max)(), '\n');
        }

        void clearScreen() const
        {
            system("cls");
        }

        int readInt(const string& message, int minValue = 0)
        {
            int value;

            while (true)
            {
                cout << message;

                if (cin >> value && value >= minValue)
                {
                    cin.ignore((numeric_limits<streamsize>::max)(), '\n');
                    return value;
                }

                cout << "Ошибка: введите корректное число.\n";
                cin.clear();
                cin.ignore((numeric_limits<streamsize>::max)(), '\n');
            }
        }

        double readDouble(const string& message, double minValue = 0)
        {
            double value;

            while (true)
            {
                cout << message;

                if (cin >> value && value >= minValue)
                {
                    cin.ignore((numeric_limits<streamsize>::max)(), '\n');
                    return value;
                }

                cout << "Ошибка: введите корректное число.\n";
                cin.clear();
                cin.ignore((numeric_limits<streamsize>::max)(), '\n');
            }
        }

        string readLine(const string& message)
        {
            string value;

            cout << message;
            getline(cin, value);

            return value;
        }

        string readPassword()
        {
            string password;
            char ch;

            cout << "Пароль: ";

            while ((ch = _getch()) != '\r')
            {
                if (ch == '\b')
                {
                    if (!password.empty())
                    {
                        password.pop_back();
                        cout << "\b \b";
                    }
                }
                else if (ch >= 32 && ch <= 126)
                {
                    password += ch;
                    cout << '*';
                }
            }

            cout << '\n';
            return password;
        }

        void printHeader(const string& title) const
        {
            clearScreen();

            cout << "============================================\n";
            cout << "       СИСТЕМА УЧЁТА ПРОДАЖ КОМПЬЮТЕРНОЙ ТЕХНИКИ\n";
            cout << "============================================\n";
            cout << "  " << title << "\n";
            cout << "--------------------------------------------\n";
        }

        void createDefaultAdmin()
        {
            if (!users.getAll().empty())
                return;

            auth.createUser(
                "admin",
                "admin123",
                "Администратор"
            );
        }

        void printProduct(const Product& product) const
        {
            cout << "\nID: " << product.getId()
                << "\nНазвание: " << product.getName()
                << "\nКатегория: " << product.getCategory()
                << "\nПроизводитель: " << product.getManufacturer()
                << "\nСерийный номер: " << product.getSerialNumber()
                << "\nЦена: " << fixed << setprecision(2)
                << product.getPrice() << " руб."
                << "\nКоличество: " << product.getQuantity()
                << "\nГарантия: " << product.getWarrantyMonths()
                << " мес.\n";
        }

        void printClient(const Client& client) const
        {
            cout << "\nID: " << client.getId()
                << "\nФИО: " << client.getName()
                << "\nТелефон: " << client.getPhone()
                << "\nТип клиента: " << client.getType() << '\n';
        }

        bool authorize()
        {
            for (int attempt = 1; attempt <= 3; attempt++)
            {
                printHeader("АВТОРИЗАЦИЯ");

                string login = readLine("Логин: ");
                string password = readPassword();
                string role;

                if (auth.authenticate(login, password, role))
                {
                    if (role == "Администратор")
                        currentUser = make_unique<Administrator>(login);
                    else
                        currentUser = make_unique<Seller>(login);

                    cout << "\nАвторизация выполнена успешно.\n";
                    Sleep(700);
                    return true;
                }

                cout << "\nНеверный логин или пароль.\n";
                cout << "Осталось попыток: " << 3 - attempt << '\n';
                Sleep(1000);
            }

            return false;
        }

        void showProducts()
        {
            printHeader("КАТАЛОГ ТОВАРОВ");

            if (products.getAll().empty())
            {
                cout << "Каталог пуст.\n";
                pause();
                return;
            }

            for (const auto& product : products.getAll())
                printProduct(product);

            pause();
        }

        void addProduct()
        {
            printHeader("ДОБАВЛЕНИЕ ТОВАРА");

            string name = readLine("Название: ");
            string category = readLine("Категория: ");
            string manufacturer = readLine("Производитель: ");
            string serial = readLine("Серийный номер: ");

            double price = readDouble("Цена: ", 0.01);
            int quantity = readInt("Количество: ");
            int warranty = readInt("Гарантия (месяцев): ");

            Product product(
                products.nextId(),
                name,
                category,
                manufacturer,
                serial,
                price,
                quantity,
                warranty
            );

            products.add(product);
            products.save();

            cout << "\nТовар успешно добавлен.\n";
            pause();
        }

        void editProduct()
        {
            printHeader("РЕДАКТИРОВАНИЕ ТОВАРА");

            int id = readInt("Введите ID товара: ", 1);
            Product* product = products.find(id);

            if (!product)
            {
                cout << "Товар не найден.\n";
                pause();
                return;
            }

            printProduct(*product);

            string value;

            value = readLine("\nНовое название (Enter — без изменений): ");
            if (!value.empty()) product->setName(value);

            value = readLine("Новая категория: ");
            if (!value.empty()) product->setCategory(value);

            value = readLine("Новый производитель: ");
            if (!value.empty()) product->setManufacturer(value);

            value = readLine("Новый серийный номер: ");
            if (!value.empty()) product->setSerialNumber(value);

            cout << "\nИзменить цену? (1 — да, 0 — нет): ";
            int choice = readInt("", 0);

            if (choice == 1)
                product->setPrice(readDouble("Новая цена: ", 0.01));

            cout << "Изменить количество? (1 — да, 0 — нет): ";
            choice = readInt("", 0);

            if (choice == 1)
                product->setQuantity(readInt("Новое количество: "));

            products.save();

            cout << "\nДанные товара обновлены.\n";
            pause();
        }

        void deleteProduct()
        {
            printHeader("УДАЛЕНИЕ ТОВАРА");

            int id = readInt("ID товара: ", 1);

            bool usedInSales = false;

            for (const auto& sale : sales.getAll())
            {
                if (sale.getProductId() == id)
                {
                    usedInSales = true;
                    break;
                }
            }

            if (usedInSales)
            {
                cout << "Нельзя удалить товар, который присутствует в истории продаж.\n";
            }
            else if (products.remove(id))
            {
                products.save();
                cout << "Товар удалён.\n";
            }
            else
            {
                cout << "Товар не найден.\n";
            }

            pause();
        }

        void searchProducts()
        {
            printHeader("ПОИСК ТОВАРОВ");

            string query = readLine("Введите название или категорию: ");

            bool found = false;

            for (const auto& product : products.getAll())
            {
                if (product.getName().find(query) != string::npos ||
                    product.getCategory().find(query) != string::npos)
                {
                    printProduct(product);
                    found = true;
                }
            }

            if (!found)
                cout << "Подходящие товары не найдены.\n";

            pause();
        }

        void sortProducts()
        {
            printHeader("СОРТИРОВКА ТОВАРОВ");

            cout << "1. По названию\n";
            cout << "2. По цене (возрастание)\n";
            cout << "3. По количеству\n";

            int choice = readInt("Выберите вариант: ", 1);

            auto& list = products.getAllMutable();

            if (choice == 1)
            {
                sort(list.begin(), list.end(),
                    [](const Product& a, const Product& b)
                    {
                        return a.getName() < b.getName();
                    });
            }
            else if (choice == 2)
            {
                sort(list.begin(), list.end(),
                    [](const Product& a, const Product& b)
                    {
                        return a.getPrice() < b.getPrice();
                    });
            }
            else if (choice == 3)
            {
                sort(list.begin(), list.end(),
                    [](const Product& a, const Product& b)
                    {
                        return a.getQuantity() < b.getQuantity();
                    });
            }
            else
            {
                cout << "Неизвестный вариант.\n";
                pause();
                return;
            }

            cout << "\nСортировка выполнена.\n";

            for (const auto& product : list)
                printProduct(product);

            pause();
        }

        void showLowStock()
        {
            printHeader("ТОВАРЫ С НИЗКИМ ОСТАТКОМ");

            int limit = readInt("Порог остатка: ", 0);
            bool found = false;

            for (const auto& product : products.getAll())
            {
                if (product.getQuantity() <= limit)
                {
                    printProduct(product);
                    found = true;
                }
            }

            if (!found)
                cout << "Таких товаров нет.\n";

            pause();
        }

        void showClients()
        {
            printHeader("СПИСОК КЛИЕНТОВ");

            if (clients.getAll().empty())
                cout << "Список клиентов пуст.\n";

            for (const auto& client : clients.getAll())
                printClient(client);

            pause();
        }

        void addClient()
        {
            printHeader("ДОБАВЛЕНИЕ КЛИЕНТА");

            string name = readLine("ФИО: ");
            string phone = readLine("Телефон: ");
            string type = readLine("Тип клиента: ");

            if (name.empty() || phone.empty() || type.empty())
            {
                cout << "Все поля должны быть заполнены.\n";
                pause();
                return;
            }

            Client client(
                clients.nextId(),
                name,
                phone,
                type
            );

            clients.add(client);
            clients.save();

            cout << "\nКлиент добавлен.\n";
            pause();
        }

        void deleteClient()
        {
            printHeader("УДАЛЕНИЕ КЛИЕНТА");

            int id = readInt("ID клиента: ", 1);

            for (const auto& sale : sales.getAll())
            {
                if (sale.getClientId() == id)
                {
                    cout << "Нельзя удалить клиента, связанного с продажами.\n";
                    pause();
                    return;
                }
            }

            if (clients.remove(id))
            {
                clients.save();
                cout << "Клиент удалён.\n";
            }
            else
            {
                cout << "Клиент не найден.\n";
            }

            pause();
        }

        void createSale()
        {
            printHeader("ОФОРМЛЕНИЕ ПРОДАЖИ");

            cout << "Список товаров:\n";

            for (const auto& product : products.getAll())
            {
                cout << "ID: " << product.getId()
                    << " | " << product.getName()
                    << " | Цена: " << product.getPrice()
                    << " | Остаток: " << product.getQuantity()
                    << '\n';
            }

            int productId = readInt("\nID товара: ", 1);

            cout << "\nСписок клиентов:\n";

            for (const auto& client : clients.getAll())
            {
                cout << "ID: " << client.getId()
                    << " | " << client.getName() << '\n';
            }

            int clientId = readInt("\nID клиента: ", 1);
            int quantity = readInt("Количество: ", 1);

            cout << "\nСпособ оплаты:\n";
            cout << "1. Наличные\n";
            cout << "2. Банковская карта\n";
            cout << "3. Безналичный расчёт\n";

            int payment = readInt("Выберите способ оплаты: ", 1);

            string paymentType;

            if (payment == 1) paymentType = "Наличные";
            else if (payment == 2) paymentType = "Банковская карта";
            else if (payment == 3) paymentType = "Безналичный расчёт";
            else
            {
                cout << "Неизвестный способ оплаты.\n";
                pause();
                return;
            }

            int id = saleService.createSale(
                clientId,
                productId,
                quantity,
                paymentType
            );

            cout << "\nПродажа успешно оформлена. Номер: " << id << '\n';
            pause();
        }

        void showSales()
        {
            printHeader("ИСТОРИЯ ПРОДАЖ");
            reportService.printSales();
            pause();
        }

        void returnSale()
        {
            printHeader("ВОЗВРАТ ТОВАРА");

            int id = readInt("Номер продажи: ", 1);

            if (saleService.returnSale(id))
                cout << "\nВозврат успешно оформлен.\n";

            pause();
        }


        void reportsMenu()
        {
            while (true)
            {
                printHeader("ОТЧЁТЫ");

                cout << "1. Сводный отчёт\n";
                cout << "2. История продаж\n";
                cout << "3. Экспорт сводного отчёта в файл\n";
                cout << "4. Отчёт о продажах за период\n";
                cout << "5. Экспорт отчёта за период в файл\n";
                cout << "0. Назад\n";

                int choice = readInt("\nВыберите действие: ", 0);

                try
                {
                    if (choice == 0)
                        return;

                    if (choice == 1)
                    {
                        reportService.printSummary();
                        pause();
                    }
                    else if (choice == 2)
                    {
                        reportService.printSales();
                        pause();
                    }
                    else if (choice == 3)
                    {
                        string fileName =
                            readLine("Имя файла (например report.txt): ");

                        if (reportService.exportSummary(fileName))
                            cout << "Отчёт сохранён.\n";
                        else
                            cout << "Не удалось создать файл.\n";

                        pause();
                    }
                    else if (choice == 4)
                    {
                        string startDate =
                            readLine("Введите начальную дату (ДД.ММ.ГГГГ): ");

                        string endDate =
                            readLine("Введите конечную дату (ДД.ММ.ГГГГ): ");

                        reportService.printPeriodReport(
                            startDate, endDate);

                        pause();
                    }
                    else if (choice == 5)
                    {
                        string startDate =
                            readLine("Введите начальную дату (ДД.ММ.ГГГГ): ");

                        string endDate =
                            readLine("Введите конечную дату (ДД.ММ.ГГГГ): ");

                        string fileName =
                            readLine("Имя файла (например period_report.txt): ");

                        if (reportService.exportPeriodReport(
                            fileName, startDate, endDate))
                        {
                            cout << "Отчёт за период сохранён.\n";
                        }
                        else
                        {
                            cout << "Не удалось создать файл.\n";
                        }

                        pause();
                    }
                    else
                    {
                        cout << "Неизвестный пункт меню.\n";
                        pause();
                    }
                }
                catch (const exception& e)
                {
                    cout << "\nОшибка: " << e.what() << '\n';
                    pause();
                }
            }
        }


        void usersMenu()
        {
            while (true)
            {
                printHeader("УПРАВЛЕНИЕ ПОЛЬЗОВАТЕЛЯМИ");

                cout << "1. Просмотреть пользователей\n";
                cout << "2. Добавить пользователя\n";
                cout << "3. Удалить пользователя\n";
                cout << "0. Назад\n";

                int choice = readInt("\nВыберите действие: ", 0);

                try
                {
                    if (choice == 0)
                        return;

                    if (choice == 1)
                    {
                        for (const auto& user : users.getAll())
                            cout << "Логин: " << user.getLogin()
                            << " | Роль: " << user.getRole() << '\n';

                        pause();
                    }
                    else if (choice == 2)
                    {
                        string login = readLine("Новый логин: ");
                        string password = readPassword();

                        cout << "Роль:\n";
                        cout << "1. Администратор\n";
                        cout << "2. Продавец\n";

                        int roleChoice = readInt("Выберите роль: ", 1);

                        string role = roleChoice == 1
                            ? "Администратор"
                            : "Продавец";

                        if (roleChoice > 2)
                            throw ValidationException("Неизвестная роль.");

                        auth.createUser(login, password, role);

                        cout << "Пользователь создан.\n";
                        pause();
                    }
                    else if (choice == 3)
                    {
                        string login = readLine("Логин пользователя: ");

                        if (login == currentUser->getName())
                            throw ValidationException("Нельзя удалить текущую учётную запись.");

                        if (auth.deleteUser(login))
                            cout << "Пользователь удалён.\n";
                        else
                            cout << "Пользователь не найден.\n";

                        pause();
                    }
                    else
                    {
                        cout << "Неизвестный пункт меню.\n";
                        pause();
                    }
                }
                catch (const exception& e)
                {
                    cout << "\nОшибка: " << e.what() << '\n';
                    pause();
                }
            }
        }

        void adminMenu()
        {
            while (true)
            {
                printHeader("МЕНЮ АДМИНИСТРАТОРА");

                cout << "Пользователь: " << currentUser->getName() << "\n\n";

                cout << "1. Просмотр товаров\n";
                cout << "2. Добавить товар\n";
                cout << "3. Редактировать товар\n";
                cout << "4. Удалить товар\n";
                cout << "5. Поиск товаров\n";
                cout << "6. Сортировка товаров\n";
                cout << "7. Товары с низким остатком\n";
                cout << "8. Просмотр клиентов\n";
                cout << "9. Добавить клиента\n";
                cout << "10. Удалить клиента\n";
                cout << "11. Оформить продажу\n";
                cout << "12. История продаж\n";
                cout << "13. Оформить возврат\n";
                cout << "14. Отчёты\n";
                cout << "15. Управление пользователями\n";
                cout << "0. Выход из учётной записи\n";

                int choice = readInt("\nВыберите действие: ", 0);

                try
                {
                    switch (choice)
                    {
                    case 1: showProducts(); break;
                    case 2: addProduct(); break;
                    case 3: editProduct(); break;
                    case 4: deleteProduct(); break;
                    case 5: searchProducts(); break;
                    case 6: sortProducts(); break;
                    case 7: showLowStock(); break;
                    case 8: showClients(); break;
                    case 9: addClient(); break;
                    case 10: deleteClient(); break;
                    case 11: createSale(); break;
                    case 12: showSales(); break;
                    case 13: returnSale(); break;
                    case 14: reportsMenu(); break;
                    case 15: usersMenu(); break;
                    case 0: return;
                    default:
                        cout << "Неизвестный пункт меню.\n";
                        pause();
                    }
                }
                catch (const exception& e)
                {
                    cout << "\nОшибка: " << e.what() << '\n';
                    pause();
                }
            }
        }

        void sellerMenu()
        {
            while (true)
            {
                printHeader("МЕНЮ ПРОДАВЦА");

                cout << "Пользователь: " << currentUser->getName() << "\n\n";

                cout << "1. Просмотр товаров\n";
                cout << "2. Поиск товаров\n";
                cout << "3. Сортировка товаров\n";
                cout << "4. Просмотр клиентов\n";
                cout << "5. Добавить клиента\n";
                cout << "6. Оформить продажу\n";
                cout << "7. История продаж\n";
                cout << "8. Отчёты\n";
                cout << "0. Выход из учётной записи\n";

                int choice = readInt("\nВыберите действие: ", 0);

                try
                {
                    switch (choice)
                    {
                    case 1: showProducts(); break;
                    case 2: searchProducts(); break;
                    case 3: sortProducts(); break;
                    case 4: showClients(); break;
                    case 5: addClient(); break;
                    case 6: createSale(); break;
                    case 7: showSales(); break;
                    case 8: reportsMenu(); break;
                    case 0: return;
                    default:
                        cout << "Неизвестный пункт меню.\n";
                        pause();
                    }
                }
                catch (const exception& e)
                {
                    cout << "\nОшибка: " << e.what() << '\n';
                    pause();
                }
            }
        }

    public:
        static StoreSystem& getInstance()
        {
            static StoreSystem instance;
            return instance;
        }

        void run()
        {
            SetConsoleCP(65001);
            SetConsoleOutputCP(65001);

            while (true)
            {
                if (!authorize())
                {
                    cout << "\nПревышено количество попыток входа.\n";
                    return;
                }

                if (dynamic_cast<Administrator*>(currentUser.get()) != nullptr)
                    adminMenu();
                else
                    sellerMenu();

                currentUser.reset();

                printHeader("ВЫХОД");
                cout << "Вы вышли из учётной записи.\n";
                Sleep(700);
            }
        }
    };
}
