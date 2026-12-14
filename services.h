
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

    public:
        ReportService(Repository<Product>& productRepository,
            Repository<Client>& clientRepository,
            Repository<Sale>& saleRepository)
            : products(productRepository),
            clients(clientRepository),
            sales(saleRepository)
        {}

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
            out << "Позиций товаров в каталоге: " << products.getAll().size() << '\n';
            out << "Единиц товара на складе: " << totalProducts << '\n';
            out << "Зарегистрировано клиентов: " << totalClients << '\n';
            out << "Завершённых продаж: " << completedSales << '\n';
            out << "Возвращённых продаж: " << returnedSales << '\n';
            out << fixed << setprecision(2);
            out << "Выручка: " << totalRevenue << " руб.\n";
            out << "===================================\n";
        }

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
    };

}
