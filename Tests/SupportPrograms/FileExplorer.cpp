#include "FileExplorer.hpp"
#include <Sts1CobcSw/FileSystem/DirectoryIterator.hpp>
#include <Sts1CobcSw/FileSystem/File.hpp>
#include <Sts1CobcSw/FileSystem/FileSystem.hpp>

#include <rodos_no_using_namespace.h>

#include <etl/string.h>
#include <etl/vector.h>

#include <cstdio>

namespace sts1cobcsw
{
using RODOS::PRINTF;
using namespace fs;

namespace
{
using Token = etl::string<30>;
using Input = etl::vector<Token, 10>;

constexpr auto stackSize = 60'000U;

Path currentWorkingDirectory = "/";

auto ReadFromInput() -> Input;
auto PrintUsageInfo() -> void;


class FileExplorer : public RODOS::StaticThread<stackSize>
{
public:
    FileExplorer() : StaticThread("FileExplorer")
    {}

private:
    auto run() -> void override
    {
        PRINTF("\nFile System Explorer\n\n");
        PrintUsageInfo();
        while(true)
        {
            PRINTF("\n%s > ", currentWorkingDirectory.c_str());
            auto input = ReadFromInput();
            if(input.empty())
            {
                continue;
            }
            auto const & command = input[0];

            if(command == "ls")
            {
                auto path = input.size() > 1 ? Path(input[1]) : currentWorkingDirectory;
                ListDirectory(path);
            }
            else if(command == "cd" and input.size() > 1)
            {
                auto result = ChangeDirectory(Path(input[1]));
                if(not result)
                {
                    PRINTF("Error: could not change directory\n");
                }
            }
            else if(command == "pwd")
            {
                PrintWorkingDirectory();
            }
            else if(command == "mkdir" and input.size() > 1)
            {
                auto result = MakeDirectory(Path(input[1]));
                if(not result)
                {
                    PRINTF("Error: could not create directory\n");
                }
            }
            else if(command == "rm" and input.size() > 1)
            {
                auto result = RemoveObject(Path(input[1]));
                if(not result)
                {
                    PRINTF("Error: could not remove\n");
                }
            }
            else if(command == "touch" and input.size() > 1)
            {
                auto result = Touch(Path(input[1]));
                if(not result)
                {
                    PRINTF("Error: could not create file\n");
                }
            }
            else
            {
                PRINTF("Unknown command\n");
                PrintUsageInfo();
            }
        }
    }
} fileExplorer;


auto PrintUsageInfo() -> void
{
    PRINTF("Commands:\n");
    PRINTF("  ls [path]      list directory\n");
    PRINTF("  cd <path>      change directory\n");
    PRINTF("  pwd            print working directory\n");
    PRINTF("  mkdir <path>   create directory\n");
    PRINTF("  touch <path>   create file\n");
    PRINTF("  rm <path>      remove file or directory\n");
}


auto ReadFromInput() -> Input
{
    auto input = Input{};
    auto token = Token{};
    char character;  // NOLINT(*init-variables)
    while((character = static_cast<char>(getchar())) != '\n')
    {
        if(character == ' ')
        {
            if(not token.empty())
            {
                input.push_back(token);
                token.clear();
            }
        }
        else
        {
            token.push_back(character);
        }
        if(input.full())
        {
            break;
        }
    }
    if(not token.empty())
    {
        input.push_back(token);
    }
    return input;
}
}


auto PrintWorkingDirectory() -> void
{
    PRINTF("%s\n", currentWorkingDirectory.c_str());
}

auto ListDirectory(Path const & path) -> void
{
    auto iteratorResult = MakeIterator(path);
    if(not iteratorResult)
    {
        PRINTF("Error: could not open directory\n");
        return;
    }
    for(auto const & entryResult : iteratorResult.value())
    {
        if(not entryResult)
        {
            PRINTF("Error reading entry\n");
            break;
        }
        auto const & entry = entryResult.value();
        if(entry.type == EntryType::file)
        {
            PRINTF("[FILE] %s (%u bytes)\n", entry.name.c_str(), entry.size);
        }
        else
        {
            PRINTF("[DIR]  %s\n", entry.name.c_str());
        }
    }
}

auto MakeDirectory(Path const & path) -> Result<void>
{
    auto result = fs::CreateDirectory(path);
    if(not result)
    {
        return result.error();
    }
    return outcome_v2::success();
}

auto RemoveObject(Path const & path) -> Result<void>
{
    auto result = fs::Remove(path);
    if(not result)
    {
        return result.error();
    }
    return outcome_v2::success();
}

auto ChangeDirectory(Path const & path) -> Result<void>
{
    auto iteratorResult = MakeIterator(path);
    if(not iteratorResult)
    {
        return iteratorResult.error();
    }
    currentWorkingDirectory = path;
    return outcome_v2::success();
}

auto Touch(Path const & path) -> Result<void>
{
    auto fileResult = Open(path, LFS_O_CREAT | LFS_O_WRONLY);
    if(not fileResult)
    {
        return fileResult.error();
    }
    return fileResult.value().Close();
}

}