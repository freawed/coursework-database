#include "Client.h"

#include <charconv>
#include <cmath>
#include <stdexcept>

namespace {

void validateName(const std::string& name) {
    if (name.find_first_not_of(" \t\n\r\f\v") == std::string::npos) {
        throw std::invalid_argument("Client name must not be blank");
    }
}

void validateAccountNumber(const std::string& accountNumber) {
    if (accountNumber.empty() || accountNumber.find_first_not_of("0123456789") != std::string::npos) {
        throw std::invalid_argument("Account number must contain only digits");
    }
}

void validateDates(const Date& birthDate, const Date& openingDate) {
    if (openingDate < birthDate) {
        throw std::invalid_argument("Opening date precedes birth date");
    }
}

void validateBalance(double balance) {
    if (!std::isfinite(balance)) {
        throw std::invalid_argument("Balance must be finite");
    }
}

}

Client::Client(int id, const std::string& name, const Date& birthDate, const std::string& phoneNumber,
               const std::string& accountNumber, ClientType clientType, bool vip,
               double balanceInRubles, const Date& openingDate, bool otherBankAccounts)
    : id(id),
    name(name),
    birthDate(birthDate),
    phoneNumber(phoneNumber),
    accountNumber(accountNumber),
    clientType(clientType),
    vip(vip),
    balanceInRubles(balanceInRubles),
    openingDate(openingDate),
    otherBankAccounts(otherBankAccounts) {
    validateName(name);
    validateAccountNumber(accountNumber);
    validateDates(birthDate, openingDate);
    validateBalance(balanceInRubles);
}

int Client::getId() const {
    return id;
}

const std::string& Client::getName() const {
    return name;
}

Date Client::getBirthDate() const {
    return birthDate;
}

const std::string& Client::getPhoneNumber() const {
    return phoneNumber;
}

const std::string& Client::getAccountNumber() const {
    return accountNumber;
}

ClientType Client::getClientType() const {
    return clientType;
}

bool Client::isVip() const {
    return vip;
}

double Client::getBalanceInRubles() const {
    return balanceInRubles;
}

std::optional<double> Client::parseBalanceInRubles(std::string_view text) {
    if (text.empty()) {
        return std::nullopt;
    }

    const auto point = text.find('.');
    if (point != std::string_view::npos) {
        const std::size_t firstDigit = text.front() == '-' ? 1 : 0;
        const auto decimalPlaces = text.size() - point - 1;
        if (point == firstDigit || decimalPlaces == 0 || decimalPlaces > 2) {
            return std::nullopt;
        }
    }

    double balance;
    const char* end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, balance, std::chars_format::fixed);
    if (parsed.ec != std::errc{} || parsed.ptr != end || !std::isfinite(balance)) {
        return std::nullopt;
    }
    return balance;
}

Date Client::getOpeningDate() const {
    return openingDate;
}

bool Client::hasOtherBankAccounts() const {
    return otherBankAccounts;
}

void Client::setName(const std::string& newName) {
    validateName(newName);
    name = newName;
}

void Client::setBirthDate(const Date& newBirthDate) {
    validateDates(newBirthDate, openingDate);
    birthDate = newBirthDate;
}

void Client::setPhoneNumber(const std::string& newPhoneNumber) {
    phoneNumber = newPhoneNumber;
}

void Client::setAccountNumber(const std::string& newAccountNumber) {
    validateAccountNumber(newAccountNumber);
    accountNumber = newAccountNumber;
}

void Client::setClientType(ClientType newClientType) {
    clientType = newClientType;
}

void Client::setVip(bool newVip) {
    vip = newVip;
}

void Client::setBalanceInRubles(double newBalanceInRubles) {
    validateBalance(newBalanceInRubles);
    balanceInRubles = newBalanceInRubles;
}

void Client::setOpeningDate(const Date& newOpeningDate) {
    validateDates(birthDate, newOpeningDate);
    openingDate = newOpeningDate;
}
