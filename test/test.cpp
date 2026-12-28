#include <cstdint>
#include <catch2/catch_all.hpp>
#include "moFileReader.hpp"

using namespace moFileLib;

#define MO_TEST_FILE "languages/nl.mo"

#define _L(str) moFR.Lookup(str)
#define _LC(ctx, str) moFR.LookupWithContext(ctx, str)

TEST_CASE("Load mo-file", "[ReadFile]")
{
    moFileReader moFR;
    CHECK(moFR.ReadFile(MO_TEST_FILE) == moFileReader::EC_SUCCESS);
}

TEST_CASE("Load not existing mo-file", "[ReadFile-fail]")
{
    moFileReader moFR;
    CHECK(moFR.ReadFile("e621.mo") == moFileReader::EC_FILENOTFOUND);
}

TEST_CASE("Count number of strings", "[Count]")
{
    moFileReader moFR;
    moFR.ReadFile(MO_TEST_FILE);
    CHECK(11 ==  moFR.GetNumStrings());
}

TEST_CASE("Empties the Lookup-Table", "[Count]")
{
    moFileReader moFR;
    moFR.ReadFile(MO_TEST_FILE);
    CHECK("Text Nederlands Een" == moFR.Lookup("String English One"));
    CHECK(11 ==  moFR.GetNumStrings());
    moFR.ClearTable();
    CHECK("String English One" == moFR.Lookup("String English One"));
    CHECK(0 ==  moFR.GetNumStrings());
}

TEST_CASE("Lookup string", "[Lookup]")
{
    moFileReader moFR;
    moFR.ReadFile(MO_TEST_FILE);
    /* This is the first comment. */
    CHECK("Text Nederlands Een" == _L("String English One"));
    /* This is the second comment. */
    CHECK("Text Nederlands Twee" == _L("String English Two"));
    /* This is the third comment.  */
    CHECK("Text Nederlands Drie" == _L("String English Three"));
}

TEST_CASE("Lookup string with unicode", "[LookupUnicode]")
{
    moFileReader moFR;
    moFR.ReadFile(MO_TEST_FILE);
    CHECK("Omrop Fryslân maakt radio en televisie in het Fries, daarmee is de omroep de enige zender van Nederland die niet in het Nederlanders uitzendt"
          == _L("Omrop Fryslân makket radio en telefyzje yn it Frysk, dêrmei is de omrop de ienige stjoerder fan Nederlân dy’t net yn it Nederlânsk útstjoert"));
    CHECK("De namme ‘Omrop Fryslân’ hâldt yn: regionaal werkenber, aktueel, ûnôfhinklik, betrouber, tagonklik, ûnderhâldend en divers"
          == _L("De naam 'Omrop Fryslân' houdt in: Regionaal herkenbaar, actueel, onafhankelijk, betrouwbaar, toegankelijk, vermakelijk en divers"));
    CHECK("Bûter, brea en brûne sûker" == moFR.Lookup("Bûter, brea en brûne sûker"));
    CHECK("veranderd ß" == _L("geändert ß"));
    CHECK("Ik 💚 Friesland" == _L("I 💚 Fryslân"));
}

TEST_CASE("Lookup string with context", "[LookupWithContext]")
{
    moFileReader moFR;
    moFR.ReadFile(MO_TEST_FILE);
    /* This is the first comment. */
    CHECK("Text Nederlands Een" == _LC("TEST|String|1", "String English"));
    /* This is the second comment. */
    CHECK("Text Nederlands Twee" == _LC("TEST|String|2", "String English"));
    /* This is the third comment.  */
    CHECK("Text Nederlands Drie" == _LC("TEST|String|3", "String English"));
}

TEST_CASE("Lookup not existing strings", "[Lookup-fail]")
{
    moFileReader moFR;
    moFR.ReadFile(MO_TEST_FILE);
    CHECK("No match" == moFR.Lookup("No match"));
    CHECK("Can't touch this" == moFR.Lookup("Can't touch this"));
}

TEST_CASE("Lookup not existing strings with context", "[LookupWithContext-fail]")
{
    moFileReader moFR;
    moFR.ReadFile(MO_TEST_FILE);
    CHECK("String English" == moFR.LookupWithContext("Nope", "String English"));
    CHECK("Not this one" == moFR.LookupWithContext("TEST|String|1", "Not this one"));
}

namespace
{
void appendUInt32LE(std::string &data, uint32_t value)
{
    data.push_back(static_cast<char>(value & 0xffU));
    data.push_back(static_cast<char>((value >> 8) & 0xffU));
    data.push_back(static_cast<char>((value >> 16) & 0xffU));
    data.push_back(static_cast<char>((value >> 24) & 0xffU));
}

std::string makeMoHeader(uint32_t numStrings)
{
    std::string data;
    appendUInt32LE(data, 0x950412DEU); // magic number
    appendUInt32LE(data, 0);           // file version
    appendUInt32LE(data, numStrings);
    appendUInt32LE(data, 28); // original-string table offset
    appendUInt32LE(data, 28); // translation-string table offset
    appendUInt32LE(data, 0);  // hash-table size
    appendUInt32LE(data, 0);  // hash-table offset
    return data;
}
} // namespace

TEST_CASE("Reject truncated mo-file declaring many strings", "[ReadFile-invalid]")
{
    moFileReader moFR;
    // Correct magic number, but no string-table data follows the header.
    // This used to be accepted and filled the lookup table with bogus
    // entries instead of reporting the file as invalid.
    CHECK(moFR.ParseData(makeMoHeader(1000000)) == moFileReader::EC_FILEINVALID);
}

TEST_CASE("Reject mo-file with a negative string length", "[ReadFile-invalid]")
{
    moFileReader moFR;
    std::string data = makeMoHeader(1);
    appendUInt32LE(data, static_cast<uint32_t>(-2)); // original length
    appendUInt32LE(data, 28);                       // original offset
    appendUInt32LE(data, 0);                        // translation length
    appendUInt32LE(data, 28);                       // translation offset
    data.push_back('x');
    CHECK(moFR.ParseData(data) == moFileReader::EC_FILEINVALID);
}

TEST_CASE("Reject a short file that is not a mo-file", "[ReadFile-invalid]")
{
    moFileReader moFR;
    CHECK(moFR.ParseData("msgid \"\"\nmsgstr \"\"\n") == moFileReader::EC_FILEINVALID);
}