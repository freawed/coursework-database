#include "ClientFile.h"

#include <array>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <system_error>

#include "ClientDatabase.h"

namespace {

namespace fs = std::filesystem;

constexpr char fileHeader[] = "CLIENTS\t3";

struct TemporaryOutput {
    fs::path directory;
    fs::path file;

    explicit TemporaryOutput(const fs::path& destination) {
        for (int attempt = 0; attempt < 100; ++attempt) {
            directory = destination;
            directory += ".tmp." + std::to_string(attempt);
            file = directory / "data";

            std::error_code error;
            if (fs::create_directory(directory, error)) {
                return;
            }
            if (error && error != std::errc::file_exists) {
                throw fs::filesystem_error("Cannot create a temporary directory", directory, error);
            }
        }
        throw std::runtime_error("No free temporary directory for saving");
    }

    TemporaryOutput(const TemporaryOutput&) = delete;
    TemporaryOutput& operator=(const TemporaryOutput&) = delete;

    ~TemporaryOutput() {
        std::error_code ignored;
        fs::remove(file, ignored);
        fs::remove(directory, ignored);
    }
};

void removeTrailingCarriageReturn(std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

Client parseClient(const std::string& line) {
    if (line.find('\r') != std::string::npos) {
        throw std::invalid_argument("Unexpected carriage return");
    }

    std::istringstream row(line);
    std::array<std::string, 10> fields;
    for (auto& field : fields) {
        if (!std::getline(row, field, '\t')) {
            throw std::invalid_argument("Expected ten fields");
        }
    }
    if (!row.eof()) {
        throw std::invalid_argument("Expected ten fields");
    }

    const auto& [idText, name, birthText, phone, account, type, vip,
                 balanceText, openingText, otherBankAccounts] = fields;

    int id = 0;
    const char* idEnd = idText.data() + idText.size();
    const auto parsedId = std::from_chars(idText.data(), idEnd, id);
    const auto balance = Client::parseBalanceInRubles(balanceText);
    Date birth;
    Date opening;
    if (parsedId.ec != std::errc{} || parsedId.ptr != idEnd || !balance) {
        throw std::invalid_argument("Invalid ID or balance");
    }
    if (!birth.setFromString(birthText) || !opening.setFromString(openingText)) {
        throw std::invalid_argument("Invalid date");
    }
    if (type != "Individual" && type != "Business") {
        throw std::invalid_argument("Unknown client type");
    }
    if (vip != "0" && vip != "1") {
        throw std::invalid_argument("VIP status must be 0 or 1");
    }

    if (otherBankAccounts != "0" && otherBankAccounts != "1") {
        throw std::invalid_argument("Other bank accounts status must be 0 or 1");
    }

    const ClientType clientType = type == "Individual" ? ClientType::Individual : ClientType::Business;
    return Client(id, name, birth, phone, account, clientType,
                  vip == "1", *balance, opening, otherBankAccounts == "1");
}

void writeClient(std::ostream& output, const Client& client) {
    if (client.getName().find_first_of("\t\r\n") != std::string::npos ||
        client.getPhoneNumber().find_first_of("\t\r\n") != std::string::npos) {
        throw std::runtime_error("Name and phone must not contain tabs or line breaks");
    }

    const ClientType type = client.getClientType();
    if (type != ClientType::Individual && type != ClientType::Business) {
        throw std::runtime_error("Unknown client type");
    }

    output << client.getId() << '\t'
           << client.getName() << '\t'
           << client.getBirthDate().toString() << '\t'
           << client.getPhoneNumber() << '\t'
           << client.getAccountNumber() << '\t'
           << (type == ClientType::Individual ? "Individual" : "Business") << '\t'
           << (client.isVip() ? '1' : '0') << '\t'
           << client.getBalanceInRubles() << '\t'
           << client.getOpeningDate().toString() << '\t'
           << (client.hasOtherBankAccounts() ? '1' : '0') << '\n';
}

}

void ClientFile::save(const ClientDatabase& database, const fs::path& path) {
    if (!path.has_filename()) {
        throw std::runtime_error("Select a file for saving");
    }

    const TemporaryOutput temporary(path);
    std::ofstream output(temporary.file, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Cannot open a temporary file for writing");
    }
    output.imbue(std::locale::classic());
    output << std::fixed << std::setprecision(2) << fileHeader << '\n';
    for (const Client& client : database) {
        writeClient(output, client);
    }
    output.close();
    if (!output) {
        throw std::runtime_error("Cannot write the database file");
    }

    fs::rename(temporary.file, path);
}

void ClientFile::load(ClientDatabase& database, const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open the database file");
    }

    std::string line;
    std::getline(input, line);
    removeTrailingCarriageReturn(line);
    if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        line.erase(0, 3);
    }
    if (line != fileHeader) {
        throw std::runtime_error("Invalid database file header or version");
    }

    ClientDatabase loaded;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        removeTrailingCarriageReturn(line);
        try {
            if (!loaded.add(parseClient(line))) {
                throw std::invalid_argument("Duplicate ID or account number");
            }
        } catch (const std::invalid_argument& error) {
            throw std::runtime_error("Line " + std::to_string(lineNumber) + ": " + error.what());
        }
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Cannot read the database file");
    }

    database.swap(loaded);
}
