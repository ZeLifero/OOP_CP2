
#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <sstream>
#include <memory>
#include <stdexcept>


namespace Store {
    
    using namespace std;

    class StoreException : public runtime_error {
    public:
        explicit StoreException(const string& message)
            : runtime_error(message) {}
    };

    class ValidationException : public StoreException {
    public:
        explicit ValidationException(const string& message)
            : StoreException(message) {}
    };

    class InsufficientStockException : public StoreException {
    public:
        InsufficientStockException()
            : StoreException("Недостаточно товара на складе.") {}
    };

    class Entity {
    protected:
        int id;

    public:
        explicit Entity(int id = 0) : id(id) {}

        virtual ~Entity() = default;

        int getId() const {
            return id;
        }

        virtual void display() const = 0;
    };

    class Person : public Entity {
    protected:
        string name;

    public:
        Person(int id = 0, const string& name = "")
            : Entity(id), name(name) {}

        string getName() const {
            return name;
        }

        void setName(const string& value) {
            name = value;
        }

        void display() const override {
            cout << name;
        }
    };

    class Employee : public Person {
    protected:
        string position;

    public:
        Employee(int id, const string& name, const string& position)
            : Person(id, name), position(position) {}

        string getPosition() const {
            return position;
        }

        void display() const override {
            cout << position << ": " << name;
        }
    };

    class Seller : public Employee {
    public:
        explicit Seller(const string& login)
            : Employee(0, login, "Продавец") {}

        void display() const override {
            cout << "Продавец: " << name;
        }
    };

    class Administrator : public Employee {
    public:
        explicit Administrator(const string& login)
            : Employee(0, login, "Администратор") {}

        void display() const override {
            cout << "Администратор: " << name;
        }
    };

    class Product : public Entity {
    private:
        string name;
        string category;
        string manufacturer;
        string serialNumber;

        double price;
        int quantity;
        int warrantyMonths;

        unique_ptr<string> description;

        static int objectCount;

    public:
        Product()
            : Entity(), price(0), quantity(0),
            warrantyMonths(0),
            description(make_unique<string>()) {
            ++objectCount;
        }

        Product(int id, const string& name,
            const string& category,
            const string& manufacturer,
            const string& serialNumber,
            double price, int quantity,
            int warrantyMonths)
            : Entity(id),
            name(name),
            category(category),
            manufacturer(manufacturer),
            serialNumber(serialNumber),
            price(price),
            quantity(quantity),
            warrantyMonths(warrantyMonths),
            description(make_unique<string>()) {
            if (price < 0 || quantity < 0 || warrantyMonths < 0)
                throw ValidationException("Некорректные параметры товара.");

            ++objectCount;
        }

        Product(const Product& other)
            : Entity(other.id),
            name(other.name),
            category(other.category),
            manufacturer(other.manufacturer),
            serialNumber(other.serialNumber),
            price(other.price),
            quantity(other.quantity),
            warrantyMonths(other.warrantyMonths),
            description(make_unique<string>(
                other.description ? *other.description : "")) {
            ++objectCount;
        }

        Product& operator=(const Product& other) {
            if (this != &other) {
                id = other.id;
                name = other.name;
                category = other.category;
                manufacturer = other.manufacturer;
                serialNumber = other.serialNumber;
                price = other.price;
                quantity = other.quantity;
                warrantyMonths = other.warrantyMonths;

                description = make_unique<string>(
                    other.description ? *other.description : "");
            }

            return *this;
        }

        Product(Product&&) noexcept = default;
        Product& operator=(Product&&) noexcept = default;

        string getName() const { return name; }
        string getCategory() const { return category; }
        string getManufacturer() const { return manufacturer; }
        string getSerialNumber() const { return serialNumber; }

        double getPrice() const { return price; }
        int getQuantity() const { return quantity; }
        int getWarrantyMonths() const { return warrantyMonths; }

        void setName(const string& value) { name = value; }
        void setCategory(const string& value) { category = value; }
        void setManufacturer(const string& value) { manufacturer = value; }
        void setSerialNumber(const string& value) { serialNumber = value; }

        void setPrice(double value) {
            if (value < 0)
                throw ValidationException("Цена не может быть отрицательной.");

            price = value;
        }

        void setPrice(double value, double discount) {
            if (discount < 0 || discount > 100)
                throw ValidationException("Некорректная скидка.");

            setPrice(value * (1.0 - discount / 100.0));
        }

        void setQuantity(int value) {
            if (value < 0)
                throw ValidationException("Количество не может быть отрицательным.");

            quantity = value;
        }

        void changeStock(int amount) {
            if (quantity + amount < 0)
                throw InsufficientStockException();

            quantity += amount;
        }

        void setDescription(const string& value) {
            if (!description)
                description = make_unique<string>();

            *description = value;
        }

        static int getObjectCount() {
            return objectCount;
        }

        void display() const override {
            cout << left
                << setw(5) << id
                << setw(25) << name
                << setw(18) << category
                << setw(15) << price
                << setw(10) << quantity
                << warrantyMonths << " мес.";
        }

        friend ostream& operator<<(ostream& out, const Product& product);
    };

    inline int Product::objectCount = 0;

    inline ostream& operator<<(ostream& out, const Product& product) {
        out << product.id << ';'
            << product.name << ';'
            << product.category << ';'
            << product.manufacturer << ';'
            << product.serialNumber << ';'
            << product.price << ';'
            << product.quantity << ';'
            << product.warrantyMonths;

        return out;
    }

    class Client : public Entity {
    private:
        string name;
        string phone;
        string type;

    public:
        Client() = default;

        Client(int id, const string& name,
            const string& phone, const string& type)
            : Entity(id), name(name), phone(phone), type(type) {}

        string getName() const { return name; }
        string getPhone() const { return phone; }
        string getType() const { return type; }

        void setName(const string& value) { name = value; }
        void setPhone(const string& value) { phone = value; }
        void setType(const string& value) { type = value; }

        void display() const override {
            cout << left
                << setw(5) << id
                << setw(25) << name
                << setw(20) << phone
                << type;
        }

        friend ostream& operator<<(ostream& out, const Client& client);
    };

    inline ostream& operator<<(ostream& out, const Client& client) {
        out << client.id << ';'
            << client.name << ';'
            << client.phone << ';'
            << client.type;

        return out;
    }

    class Sale : public Entity {
    private:
        string date;
        int clientId = 0;
        int productId = 0;
        int quantity = 0;

        double total = 0;

        string paymentType;
        string status = "Завершена";

    public:
        Sale() = default;

        Sale(int id, const string& date,
            int clientId, int productId,
            int quantity, double total,
            const string& paymentType)
            : Entity(id),
            date(date),
            clientId(clientId),
            productId(productId),
            quantity(quantity),
            total(total),
            paymentType(paymentType) {}

        string getDate() const { return date; }
        int getClientId() const { return clientId; }
        int getProductId() const { return productId; }
        int getQuantity() const { return quantity; }
        double getTotal() const { return total; }
        string getPaymentType() const { return paymentType; }
        string getStatus() const { return status; }

        void setStatus(const string& value) {
            status = value;
        }

        void display() const override {
            cout << "Продажа №" << id
                << " | Дата: " << date
                << " | Клиент: " << clientId
                << " | Товар: " << productId
                << " | Количество: " << quantity
                << " | Сумма: " << fixed << setprecision(2) << total
                << " | Оплата: " << paymentType
                << " | Статус: " << status << '\n';
        }

        friend ostream& operator<<(ostream& out, const Sale& sale);
    };

    inline ostream& operator<<(ostream& out, const Sale& sale) {
        out << sale.id << ';'
            << sale.date << ';'
            << sale.clientId << ';'
            << sale.productId << ';'
            << sale.quantity << ';'
            << sale.total << ';'
            << sale.paymentType << ';'
            << sale.status;

        return out;
    }

    class UserAccount {
    private:
        string login;
        string passwordHash;
        string role;

    public:
        UserAccount() = default;

        UserAccount(const string& login,
            const string& passwordHash,
            const string& role)
            : login(login),
            passwordHash(passwordHash),
            role(role) {}

        string getLogin() const { return login; }
        string getPasswordHash() const { return passwordHash; }
        string getRole() const { return role; }

        friend ostream& operator<<(ostream& out, const UserAccount& user);
    };

    inline ostream& operator<<(ostream& out, const UserAccount& user) {
        out << user.login << ';'
            << user.passwordHash << ';'
            << user.role;

        return out;
    }
    
    template <typename T>
    int getMaximumId(const vector<T>& items) {
        int maximum = 0;

        for (const auto& item : items) {
            if (item.getId() > maximum)
                maximum = item.getId();
        }

        return maximum;
    }

}