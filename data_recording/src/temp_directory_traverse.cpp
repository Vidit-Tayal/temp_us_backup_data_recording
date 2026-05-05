#include <iostream>
#include <filesystem>
#include <vector>

struct FileInfo
{
    std::string m_date;
    std::string m_underlyingSymbol;
    std::string m_symbol;
    std::string m_filepath;

    FileInfo(const std::string &date, const std::string &underlyingSymbol, const std::string &symbol, const std::string &filepath)
        : m_date(date), m_underlyingSymbol(underlyingSymbol), m_symbol(symbol), m_filepath(filepath) {}

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "FileInfo {";
        oss << "Date: " << m_date << ", ";
        oss << "Underlying Symbol: " << m_underlyingSymbol << ", ";
        oss << "Symbol: " << m_symbol << ", ";
        oss << "Path: " << m_filepath;
        oss << "}";
        return oss.str();
    }
};

const std::string srcDir = "/mnt/INTERNAL_DATA2/us/opra_compressed_data";

std::vector<FileInfo> m_files;

void getAllFiles()
{
    for (const auto &dateDir : std::filesystem::directory_iterator(srcDir))
    {
        if (!dateDir.is_directory())
        {
            continue;
        }

        const std::string date = dateDir.path().filename().string();

        for (const auto &underlyingSymbolDir : std::filesystem::directory_iterator(dateDir.path()))
        {
            if (!underlyingSymbolDir.is_directory())
            {
                continue;
            }
            const std::string underlyingSymbol = underlyingSymbolDir.path().filename().string();

            for (const auto &filepath : std::filesystem::directory_iterator(underlyingSymbolDir.path()))
            {
                if (filepath.is_directory() || filepath.path().extension().string() != ".zst")
                {
                    continue;
                }
                const std::string symbol = filepath.path().stem().stem().string();

                m_files.emplace_back(FileInfo(date, underlyingSymbol, symbol, filepath.path().string()));
            }
        }
    }


    std::cout<<m_files.size()<<std::endl;
}

int main()
{
    getAllFiles();
}