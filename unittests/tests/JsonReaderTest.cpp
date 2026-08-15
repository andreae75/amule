#include <muleunit/test.h>
#include <common/JsonReader.h>

using namespace muleunit;

DECLARE_SIMPLE(JsonReader)


TEST(JsonReader, Scalars)
{
	CJsonValue value;

	ASSERT_TRUE(value.Parse("42"));
	ASSERT_EQUALS(CJsonValue::Number, value.GetType());
	ASSERT_EQUALS(42l, value.GetLong());

	ASSERT_TRUE(value.Parse("-17.5e2"));
	ASSERT_EQUALS(-1750l, value.GetLong());

	ASSERT_TRUE(value.Parse("true"));
	ASSERT_TRUE(value.GetBool());

	ASSERT_TRUE(value.Parse("false"));
	ASSERT_TRUE(!value.GetBool(true));

	ASSERT_TRUE(value.Parse("null"));
	ASSERT_TRUE(value.IsNull());

	ASSERT_TRUE(value.Parse("\"text\""));
	ASSERT_EQUALS(wxString("text"), value.GetString());

	// Whitespace around a document is not content
	ASSERT_TRUE(value.Parse("  \r\n\t 7 \n"));
	ASSERT_EQUALS(7l, value.GetLong());
}


TEST(JsonReader, Escapes)
{
	CJsonValue value;

	ASSERT_TRUE(value.Parse("\"a\\\"b\""));
	ASSERT_EQUALS(wxString("a\"b"), value.GetString());

	ASSERT_TRUE(value.Parse("\"a\\\\b\""));
	ASSERT_EQUALS(wxString("a\\b"), value.GetString());

	ASSERT_TRUE(value.Parse("\"a\\/b\\tc\\nd\""));
	ASSERT_EQUALS(wxString("a/b\tc\nd"), value.GetString());

	// An escaped quote must not end the string: the whole point of doing
	// this properly rather than looking for the next '"'.
	ASSERT_TRUE(value.Parse("{\"k\":\"say \\\"hi\\\", then go\"}"));
	ASSERT_EQUALS(wxString("say \"hi\", then go"), value.Get("k").GetString());

	ASSERT_TRUE(value.Parse("\"\\u00e8\""));
	ASSERT_EQUALS(wxString(wxUniChar(0xE8)), value.GetString());

	// A surrogate pair is one character, not two
	ASSERT_TRUE(value.Parse("\"\\ud83d\\ude00\""));
	ASSERT_EQUALS(wxString(wxUniChar(0x1F600)), value.GetString());
}


TEST(JsonReader, Containers)
{
	CJsonValue value;

	ASSERT_TRUE(value.Parse("[]"));
	ASSERT_TRUE(value.IsArray());
	ASSERT_EQUALS(0u, (unsigned)value.GetCount());

	ASSERT_TRUE(value.Parse("{}"));
	ASSERT_TRUE(value.IsObject());
	ASSERT_EQUALS(0u, (unsigned)value.GetCount());

	ASSERT_TRUE(value.Parse("[1, \"two\", null, {\"three\": 3}]"));
	ASSERT_EQUALS(4u, (unsigned)value.GetCount());
	ASSERT_EQUALS(1l, value.At(0).GetLong());
	ASSERT_EQUALS(wxString("two"), value.At(1).GetString());
	ASSERT_TRUE(value.At(2).IsNull());
	ASSERT_EQUALS(3l, value.At(3).Get("three").GetLong());

	ASSERT_TRUE(value.Parse("{\"a\": {\"b\": [10, 20]}}"));
	ASSERT_EQUALS(20l, value.Get("a").Get("b").At(1).GetLong());
	ASSERT_EQUALS(wxString("a"), value.GetKeyAt(0));
}


TEST(JsonReader, MissingIsNullNotACrash)
{
	CJsonValue value;
	ASSERT_TRUE(value.Parse("{\"a\": [1]}"));

	// Every one of these asks for something that is not there. The point
	// is that a caller can walk a shape it expects without checking each
	// step, and get an empty answer rather than a crash.
	ASSERT_TRUE(value.Get("nope").IsNull());
	ASSERT_TRUE(value.Get("nope").Get("deeper").At(3).IsNull());
	ASSERT_TRUE(value.Get("a").At(99).IsNull());
	ASSERT_EQUALS(wxString("fallback"), value.Get("nope").GetString("fallback"));
	ASSERT_EQUALS(5l, value.Get("nope").GetLong(5));
	ASSERT_EQUALS(0u, (unsigned)value.Get("a").At(0).GetCount());
}


TEST(JsonReader, Malformed)
{
	CJsonValue value;
	wxString error;

	const char* const broken[] = {
		"",
		"{",
		"[",
		"{\"a\"}",
		"{\"a\": }",
		"{\"a\": 1,}",
		"[1 2]",
		"\"unterminated",
		"\"bad \\q escape\"",
		"\"bad \\u12 escape\"",
		"tru",
		"01x",
		"-",
		"1 2",
		"{} trailing"
	};

	for (size_t i = 0; i < sizeof(broken) / sizeof(broken[0]); ++i) {
		error.Clear();
		ASSERT_TRUE(!value.Parse(broken[i], &error));
		// A failure has to say something, and say where
		ASSERT_TRUE(!error.IsEmpty());
		// A failed parse leaves nothing half-built behind
		ASSERT_TRUE(value.IsNull());
	}
}


TEST(JsonReader, DeepNestingIsRefusedNotRecursedIntoTheGround)
{
	wxString deep;
	for (int i = 0; i < 5000; ++i) {
		deep += "[";
	}

	CJsonValue value;
	wxString error;
	ASSERT_TRUE(!value.Parse(deep, &error));
	ASSERT_TRUE(!error.IsEmpty());
}
