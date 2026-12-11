// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_TESTS_MAREACATALOGUEHELPERS_HPP)
    #define MAREA_TESTS_MAREACATALOGUEHELPERS_HPP

    #include "tests/MAREASemaHelpers.hpp"

    #include <algorithm>
    #include <filesystem>
    #include <fstream>
    #include <sstream>
    #include <string>
    #include <vector>

// INFO: how the language catalogue reads an item: every test that reads one, the catalogue and the parity test, reads
// it with the same resolver and the same registry, so a program means the same in both.
struct MAREA_ItemFile
{
    std::string relativePath;
    std::string source;
};

// INFO: a namespace that the resolver finds for every item, so an item with one file can use a name of another
// namespace. It is parsed once and every check only reads its tree.
inline const MAREA_AstNode *MAREA_fixtureShapes()
{
    static MAREA_ParseFixture parser;

    static const MAREA_ParseExcept PARSED{ parser.MAREA_parse(MAREA_lines({
        "namespace fixture.shapes;",
        "#[visibility = public]",
        "structure Box",
        "    open: sinteger32;",
        "    #[visibility = private]",
        "    secret: sinteger32;",
        "end",
        "#[visibility = private]",
        "structure Hidden",
        "end",
        "implementation Box",
        "    #[visibility = private]",
        "    function conceal(self: Box)",
        "    end",
        "    function reveal(self: Box)",
        "    end",
        "end",
        "function make(): Box",
        "    return Box{ open = 1, secret = 2 };",
        "end",
        "opaque structure Texture;",
        "enum Color",
        "    Red;",
        "    Green;",
        "end",
    })) };

    return (PARSED == MAREA_PARSE_EXCEPT_SUCCESS) ? parser.root : nullptr;
}

inline std::string MAREA_readFile(const std::filesystem::path &path)
{
    std::ifstream stream(path, std::ios::binary);

    std::ostringstream buffer;

    buffer << stream.rdbuf();

    return buffer.str();
}

// INFO: the shipped source of marea.math, so an item uses the types that the language ships. It is parsed once.
inline const MAREA_AstNode *MAREA_shippedMath()
{
    static MAREA_ParseFixture parser;

    static const std::string SOURCE{ MAREA_readFile(MAREA_mathSourcePath()) };

    static const bool PARSED{ !SOURCE.empty() && (parser.MAREA_parse(SOURCE) == MAREA_PARSE_EXCEPT_SUCCESS) };

    return PARSED ? parser.root : nullptr;
}

// INFO: an item whose second line is '-- shipped: <path>' is a source file that the language ships: it is checked with
// that path and with the shipped library source input of sema. Any other item gives an empty path.
inline std::string MAREA_shippedPathOf(const std::string &source)
{
    const std::string MARK{ "-- shipped: " };

    const std::size_t SECOND{ source.find('\n') };

    if ((SECOND == std::string::npos) || (source.compare(SECOND + 1, MARK.size(), MARK) != 0)) {
        return "";
    }

    const std::size_t BEGIN{ SECOND + 1 + MARK.size() };

    return source.substr(BEGIN, source.find('\n', BEGIN) - BEGIN);
}

inline MAREA_SemaImportResult MAREA_resolveLibrary(const std::string &text, const MAREA_AstNode **outRoot)
{
    if ((text == "marea.math") && (MAREA_shippedMath() != nullptr)) {
        *outRoot = MAREA_shippedMath();

        return MAREA_SEMA_IMPORT_RESULT_FOUND;
    }

    if (text == "fixture.shapes") {
        *outRoot = MAREA_fixtureShapes();

        return MAREA_SEMA_IMPORT_RESULT_FOUND;
    }

    const auto STARTS{ [&text](const std::string &prefix) { return text.compare(0, prefix.size(), prefix) == 0; } };

    const bool EXTERNAL{ STARTS("collections.") || STARTS("concurrency.") || STARTS("arenas.") || (text == "text") || STARTS("c.") || (text == "demo") || (text == "marea.array") || (text == "marea.vector") || (text == "marea.tuple") || (text == "marea.memory") || (text == "marea.tasks") || STARTS("demo.") };

    return EXTERNAL ? MAREA_SEMA_IMPORT_RESULT_EXTERNAL : MAREA_SEMA_IMPORT_RESULT_NOT_FOUND;
}

// INFO: the namespace on the 'namespace <name>;' line of a file, empty when it has no such line.
inline std::string MAREA_declaredNamespace(const std::string &source)
{
    const std::string MARK{ "\nnamespace " };

    const std::string TEXT{ "\n" + source };

    const std::size_t FOUND{ TEXT.find(MARK) };

    if (FOUND == std::string::npos) {
        return "";
    }

    const std::size_t BEGIN{ FOUND + MARK.size() };

    return TEXT.substr(BEGIN, TEXT.find(';', BEGIN) - BEGIN);
}

// INFO: the program of an item and the resolver that every check of it uses. The line '-- file: <path>' ends the first
// file and starts the second one, and the path gives its namespace: 'shapes/library.marea' is shapes.library. With a
// second file the resolver also finds the first one, so the two can import each other. The trees live as long as this.
class MAREA_CatalogueProgram
{
  public:
    explicit MAREA_CatalogueProgram(const std::string &source) : first(source)
    {
        const std::string MARK{ "\n-- file: " };

        const std::size_t FOUND{ source.find(MARK) };

        if (FOUND == std::string::npos) {
            return;
        }

        first = source.substr(0, FOUND + 1);

        const std::size_t BEGIN{ FOUND + MARK.size() };

        const std::size_t END{ source.find('\n', BEGIN) };

        _secondPath = source.substr(BEGIN, END - BEGIN);

        const std::string SECOND{ (END == std::string::npos) ? "" : source.substr(END + 1) };

        const std::filesystem::path PATH{ _secondPath };

        _secondName = (PATH.parent_path() / PATH.stem()).generic_string();

        std::replace(_secondName.begin(), _secondName.end(), '/', '.');

        if (PATH.extension() != ".marea") {
            error = "the second file needs a path that ends in .marea, got '" + _secondPath + "'";
        } else if (("\n" + SECOND).find(MARK) != std::string::npos) {
            error = "an item holds one second file only";
        } else if (MAREA_declaredNamespace(SECOND) != _secondName) {
            error = "the second file " + _secondPath + " must declare the namespace " + _secondName;
        } else if ((MAREA_LexContextSetFileName(_secondParser.lexer.context, _secondPath.c_str()) != MAREA_LEX_EXCEPT_SUCCESS) || (_secondParser.MAREA_parse(SECOND) != MAREA_PARSE_EXCEPT_SUCCESS) || !_secondParser.MAREA_codes().empty()) {
            error = "the second file " + _secondPath + " does not lex and parse clean";
        } else if (_firstParser.MAREA_parse(first) == MAREA_PARSE_EXCEPT_SUCCESS) {
            _firstName = MAREA_declaredNamespace(first);
        }
    }

    MAREA_SemaImportResult MAREA_resolve(const std::string &text, const MAREA_AstNode **outRoot)
    {
        if (!_secondName.empty() && (text == _secondName)) {
            *outRoot = _secondParser.root;

            return MAREA_SEMA_IMPORT_RESULT_FOUND;
        }

        if (!_firstName.empty() && (text == _firstName)) {
            *outRoot = _firstParser.root;

            return MAREA_SEMA_IMPORT_RESULT_FOUND;
        }

        return MAREA_resolveLibrary(text, outRoot);
    }

    std::string first;
    std::string error;

  private:
    std::string _secondPath;
    MAREA_ParseFixture _firstParser;
    MAREA_ParseFixture _secondParser;
    std::string _firstName;
    std::string _secondName;
};

inline std::vector<MAREA_ItemFile> MAREA_collectItems()
{
    std::vector<MAREA_ItemFile> result;

    const std::filesystem::path ROOT{ MAREA_TESTS_LANGUAGE_DIRECTORY };

    for (const std::filesystem::directory_entry &entry : std::filesystem::recursive_directory_iterator(ROOT)) {
        if (entry.is_regular_file() && (entry.path().extension() == ".marea")) {
            result.push_back({ std::filesystem::relative(entry.path(), ROOT).generic_string(), MAREA_readFile(entry.path()) });
        }
    }

    std::sort(result.begin(), result.end(), [](const MAREA_ItemFile &left, const MAREA_ItemFile &right) { return left.relativePath < right.relativePath; });

    return result;
}

#endif
