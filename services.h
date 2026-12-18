
#pragma once

#include "models.h"
#include "repository.h"
#include "security.h"

#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <algorithm>

namespace Store
{
    using namespace std;

    class AuthService
    {
    private:
        Repository<UserAccount>& users;

    public:
        explicit AuthService(Repository<UserAccount>& repository)
            : users(repository)
        {}

        bool loginExists(const string& login) const
        {
            for (const auto& user : users.getAll())
            {
                if (user.getLogin() == login)
                    return true;
            }

            return false;
        }

        bool authenticate(const string& login,
            const string& password,
            string& role) const
        {
            for (const auto& user : users.getAll())
            {
                if (user.getLogin() == login &&
                    PasswordHasher::verify(password, user.getPasswordHash()))
                {
                    role = user.getRole();
                    return true;
                }
            }

            return false;
        }

        bool createUser(const string& login,
            const string& password,
            const string& role)
        {
            if (login.empty() || password.empty())
                throw ValidationException("Логин и пароль не могут быть пустыми.");

            if (loginExists(login))
                throw ValidationException("Пользователь с таким логином уже существует.");

            if (role != "Администратор" && role != "Продавец")
                throw ValidationException("Указана неизвестная роль.");

            UserAccount user(
                login,
                PasswordHasher::create(password),
                role
            );

            users.add(user);
            users.save();

            return true;
        }

        bool deleteUser(const string& login)
        {
            auto& records = users.getAllMutable();

            auto it = find_if(records.begin(), records.end(),
                [&](const UserAccount& user)
                {
                    return user.getLogin() == login;
                });

            if (it == records.end())
                return false;

            records.erase(it);
            users.save();

            return true;
        }
    };

    class SaleService
    {
    private:
        Repository<Product>& products;
        Repository<Client>& clients;
        Repository<Sale>& sales;

        string currentDate() const
        {
            time_t now = time(nullptr);
            tm localTime{};

            #ifdef _WIN32
            localtime_s(&localTime, &now);
            #else
            localtime_r(&now, &localTime);
            #endif

            stringstream result;
            result << put_time(&localTime, "%d.%m.%Y");

            return result.str();
        }

    public:
        SaleService(Repository<Product>& productRepository,
            Repository<Client>& clientRepository,
            Repository<Sale>& saleRepository)
            : products(productRepository),
            clients(clientRepository),
            sales(saleRepository)
        {}

        int createSale(int clientId,
            int productId,
            int quantity,
            const string& paymentType)
        {
            if (quantity <= 0)
                throw ValidationException("Количество товара должно быть больше нуля.");

            Client* client = clients.find(clientId);
            if (client == nullptr)
                throw ValidationException("Клиент не найден.");

            Product* product = products.find(productId);
            if (product == nullptr)
                throw ValidationException("Товар не найден.");

            if (product->getQuantity() < quantity)
                throw InsufficientStockException();

            if (paymentType.empty())
                throw ValidationException("Не указан способ оплаты.");

            double total = product->getPrice() * quantity;

            int saleId = sales.nextId();

            Sale sale(
                saleId,
                currentDate(),
                clientId,
                productId,
                quantity,
                total,
                paymentType
            );

            product->setQuantity(product->getQuantity() - quantity);

            try
            {
                sales.add(sale);
                products.save();
                sales.save();
            }
            catch (...)
            {
                product->setQuantity(product->getQuantity() + quantity);
                products.save();
                throw;
            }

            return saleId;
        }

        bool returnSale(int saleId)
        {
            Sale* sale = sales.find(saleId);

            if (sale == nullptr)
                throw ValidationException("Продажа не найдена.");

            if (sale->getStatus() == "Возвращена")
                throw ValidationException("Эта продажа уже была возвращена.");

            Product* product = products.find(sale->getProductId());

            if (product == nullptr)
                throw ValidationException("Товар из продажи не найден.");

            product->setQuantity(
                product->getQuantity() + sale->getQuantity()
            );

            sale->setStatus("Возвращена");

            products.save();
            sales.save();

            return true;
        }

        const vector<Sale>& getSales() const
        {
            return sales.getAll();
        }
    };


    class ReportService
    {
    private:
        Repository<Product>& products;
        Repository<Client>& clients;
        Repository<Sale>& sales;

        // Преобразование даты ДД.ММ.ГГГГ в числовой формат ГГГГММДД
        bool parseDate(const string& date, int& result) const
        {
            if (date.length() != 10 ||
                date[2] != '.' || date[5] != '.')
                return false;

            for (int i = 0; i < 10; i++)
            {
                if (i == 2 || i == 5)
                    continue;

                if (date[i] < '0' || date[i] > '9')
                    return false;
            }

            int day = stoi(date.substr(0, 2));
            int month = stoi(date.substr(3, 2));
            int year = stoi(date.substr(6, 4));

            if (year < 1 || month < 1 || month > 12)
                return false;

            int daysInMonth[] =
            {
                31, 28, 31, 30, 31, 30,
                31, 31, 30, 31, 30, 31
            };

            bool leapYear =
                (year % 400 == 0) ||
                (year % 4 == 0 && year % 100 != 0);

            if (leapYear)
                daysInMonth[1] = 29;

            if (day < 1 || day > daysInMonth[month - 1])
                return false;

            result = year * 10000 + month * 100 + day;

            return true;
        }

    public:
        ReportService(Repository<Product>& productRepository,
            Repository<Client>& clientRepository,
            Repository<Sale>& saleRepository)
            : products(productRepository),
            clients(clientRepository),
            sales(saleRepository)
        {}

        // Общий сводный отчёт
        void printSummary(ostream& out = cout) const
        {
            double totalRevenue = 0;
            int completedSales = 0;
            int returnedSales = 0;
            int totalProducts = 0;
            int totalClients = static_cast<int>(clients.getAll().size());

            for (const auto& product : products.getAll())
                totalProducts += product.getQuantity();

            for (const auto& sale : sales.getAll())
            {
                if (sale.getStatus() == "Возвращена")
                {
                    returnedSales++;
                }
                else
                {
                    completedSales++;
                    totalRevenue += sale.getTotal();
                }
            }

            out << "\n========== СВОДНЫЙ ОТЧЁТ ==========\n";
            out << "Позиций товаров в каталоге: "
                << products.getAll().size() << '\n';
            out << "Единиц товара на складе: "
                << totalProducts << '\n';
            out << "Зарегистрировано клиентов: "
                << totalClients << '\n';
            out << "Завершённых продаж: " << completedSales << '\n';
            out << "Возвращённых продаж: " << returnedSales << '\n';
            out << fixed << setprecision(2);
            out << "Выручка: " << totalRevenue << " руб.\n";
            out << "===================================\n";
        }

        // Отчёт о продажах за выбранный период
        void printPeriodReport(
            const string& startDate,
            const string& endDate,
            ostream& out = cout) const
        {
            int startKey, endKey;

            if (!parseDate(startDate, startKey))
                throw ValidationException(
                    "Некорректная начальная дата. Используйте ДД.ММ.ГГГГ.");

            if (!parseDate(endDate, endKey))
                throw ValidationException(
                    "Некорректная конечная дата. Используйте ДД.ММ.ГГГГ.");

            if (startKey > endKey)
                throw ValidationException(
                    "Начальная дата не может быть позже конечной.");

            double totalRevenue = 0;
            int completedSales = 0;
            int returnedSales = 0;

            const Sale* maxSale = nullptr;

            for (const auto& sale : sales.getAll())
            {
                int saleDateKey;

                if (!parseDate(sale.getDate(), saleDateKey))
                    continue;

                if (saleDateKey < startKey || saleDateKey > endKey)
                    continue;

                if (sale.getStatus() == "Возвращена")
                {
                    returnedSales++;
                    continue;
                }

                completedSales++;
                totalRevenue += sale.getTotal();

                if (maxSale == nullptr ||
                    sale.getTotal() > maxSale->getTotal())
                {
                    maxSale = &sale;
                }
            }

            out << "\n========== ОТЧЁТ ЗА ПЕРИОД ==========\n";
            out << "Начальная дата: " << startDate << '\n';
            out << "Конечная дата: " << endDate << '\n';

            out << "\nКоличество завершённых продаж: "
                << completedSales << '\n';

            out << "Количество возвращённых продаж: "
                << returnedSales << '\n';

            out << fixed << setprecision(2);
            out << "Общая выручка: "
                << totalRevenue << " руб.\n";

            if (maxSale != nullptr)
            {
                out << "\nСамая дорогая продажа:\n";
                out << "Номер продажи: "
                    << maxSale->getId() << '\n';
                out << "Дата: "
                    << maxSale->getDate() << '\n';
                out << "Стоимость: "
                    << maxSale->getTotal() << " руб.\n";
            }
            else
            {
                out << "\nЗавершённых продаж за выбранный период нет.\n";
            }

            out << "=====================================\n";
        }

        // Просмотр истории продаж
        void printSales(ostream& out = cout) const
        {
            out << "\n========== СПИСОК ПРОДАЖ ==========\n";

            if (sales.getAll().empty())
            {
                out << "Продажи отсутствуют.\n";
                return;
            }

            for (const auto& sale : sales.getAll())
                out << sale << '\n';

            out << "===================================\n";
        }

        // Экспорт общего отчёта
        bool exportSummary(const string& fileName) const
        {
            ofstream file(fileName);

            if (!file.is_open())
                return false;

            printSummary(file);
            printSales(file);

            file.close();
            return true;
        }

        // Экспорт отчёта за выбранный период
        bool exportPeriodReport(
            const string& fileName,
            const string& startDate,
            const string& endDate) const
        {
            ofstream file(fileName);

            if (!file.is_open())
                return false;

            printPeriodReport(startDate, endDate, file);

            file.close();
            return true;
        }
    };


}
