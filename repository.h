
#pragma once

#include "models.h"
#include <fstream>
#include <algorithm>
#include <functional>
#include <sstream>
#include <filesystem>


namespace Store {

    using namespace std;

    inline vector<string> splitRecord(const string& line) {
        vector<string> fields;
        string field;
        stringstream stream(line);

        while (getline(stream, field, ';'))
            fields.push_back(field);

        return fields;
    }

    inline Product parseProduct(const string& line) {
        vector<string> f = splitRecord(line);

        if (f.size() != 8)
            throw StoreException("Некорректная запись товара.");

        return Product(
            stoi(f[0]), f[1], f[2], f[3], f[4],
            stod(f[5]), stoi(f[6]), stoi(f[7])
        );
    }

    inline Client parseClient(const string& line) {
        vector<string> f = splitRecord(line);

        if (f.size() != 4)
            throw StoreException("Некорректная запись клиента.");

        return Client(stoi(f[0]), f[1], f[2], f[3]);
    }

    inline Sale parseSale(const string& line) {
        vector<string> f = splitRecord(line);

        if (f.size() != 8)
            throw StoreException("Некорректная запись продажи.");

        Sale sale(
            stoi(f[0]), f[1], stoi(f[2]), stoi(f[3]),
            stoi(f[4]), stod(f[5]), f[6]
        );

        sale.setStatus(f[7]);
        return sale;
    }

    inline UserAccount parseUser(const string& line) {
        vector<string> f = splitRecord(line);

        if (f.size() != 3)
            throw StoreException("Некорректная запись пользователя.");

        return UserAccount(f[0], f[1], f[2]);
    }

    template <typename T>
    class Repository {
    private:
        vector<T> records;
        string fileName;

        T parse(const string& line) const;

    public:
        explicit Repository(const string& path) : fileName(path) {
            filesystem::path parent = filesystem::path(fileName).parent_path();

            if (!parent.empty()) {
                filesystem::create_directories(parent);
            }

            load();
        }

        void load() {
            records.clear();

            ifstream file(fileName);

            if (!file.is_open())
                return;

            string line;

            while (getline(file, line)) {
                if (line.empty())
                    continue;

                try {
                    records.push_back(parse(line));
                }
                catch (const exception&) {
                    throw StoreException(
                        "Ошибка чтения записи в файле: " + fileName
                    );
                }
            }

            if (file.bad())
                throw StoreException("Ошибка чтения файла: " + fileName);
        }

        void save() const {
            ofstream file(fileName, ios::trunc);

            if (!file.is_open())
                throw StoreException("Не удалось открыть файл: " + fileName);

            for (const auto& item : records)
                file << item << '\n';

            if (!file.good())
                throw StoreException("Ошибка записи файла: " + fileName);
        }

        const vector<T>& getAll() const {
            return records;
        }

        vector<T>& getAllMutable() {
            return records;
        }

        void add(const T& item) {
            records.push_back(item);
            save();
        }

        template <typename Predicate>
        T* find(Predicate predicate) {
            auto it = find_if(
                records.begin(), records.end(), predicate
            );

            return it == records.end() ? nullptr : &(*it);
        }
        T* find(int id)
        {
            for (auto& item : records)
            {
                if (item.getId() == id)
                    return &item;
            }

            return nullptr;
        }

        const T* find(int id) const
        {
            for (const auto& item : records)
            {
                if (item.getId() == id)
                    return &item;
            }

            return nullptr;
        }
        template <typename Predicate>
        const T* find(Predicate predicate) const {
            auto it = find_if(
                records.begin(), records.end(), predicate
            );

            return it == records.end() ? nullptr : &(*it);
        }

        template <typename Predicate>
        bool remove(Predicate predicate) {
            size_t oldSize = records.size();

            records.erase(
                remove_if(records.begin(), records.end(), predicate),
                records.end()
            );

            if (oldSize != records.size()) {
                save();
                return true;
            }

            return false;
        }
        bool remove(int id)
        {
            auto it = find_if(records.begin(), records.end(),
                [id](const T& item)
                {
                    return item.getId() == id;
                });

            if (it == records.end())
                return false;

            records.erase(it);
            save();

            return true;
        }
        int nextId() const {
            return getMaximumId(records) + 1;
        }

        void sortById() {
            sort(records.begin(), records.end(),
                [](const T& a, const T& b) {
                    return a.getId() < b.getId();
                });
        }
    };

    template <>
    inline Product Repository<Product>::parse(const string& line) const {
        return parseProduct(line);
    }

    template <>
    inline Client Repository<Client>::parse(const string& line) const {
        return parseClient(line);
    }

    template <>
    inline Sale Repository<Sale>::parse(const string& line) const {
        return parseSale(line);
    }

    template <>
    inline UserAccount Repository<UserAccount>::parse(const string& line) const {
        return parseUser(line);
    }

}