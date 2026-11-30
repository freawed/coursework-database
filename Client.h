#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "Date.h"

enum class ClientType {
    Individual,
    Business
};

class Client {
private:
    int id;
    std::string name;
    Date birthDate;
    std::string phoneNumber;
    std::string accountNumber;
    ClientType clientType;
    bool vip;
    double balanceInRubles;
    Date openingDate;
    bool otherBankAccounts;

public:
    Client(int id, const std::string& name, const Date& birthDate,
           const std::string& phoneNumber, const std::string& accountNumber,
           ClientType clientType, bool vip, double balanceInRubles,
           const Date& openingDate, bool otherBankAccounts = false);
    int getId() const;
    const std::string& getName() const;
    Date getBirthDate() const;
    const std::string& getPhoneNumber() const;
    const std::string& getAccountNumber() const;
    ClientType getClientType() const;
    bool isVip() const;
    double getBalanceInRubles() const;
    static std::optional<double> parseBalanceInRubles(std::string_view text);
    Date getOpeningDate() const;
    bool hasOtherBankAccounts() const;

    void setName(const std::string& name);
    void setBirthDate(const Date& birthDate);
    void setPhoneNumber(const std::string& phoneNumber);
    void setAccountNumber(const std::string& accountNumber);
    void setClientType(ClientType clientType);
    void setVip(bool vip);
    void setBalanceInRubles(double balanceInRubles);
    void setOpeningDate(const Date& openingDate);
};
