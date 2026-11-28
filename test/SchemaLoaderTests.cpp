// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#include <gtest/gtest.h>

#include "SchemaLoader.h"

#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace graphql;

using namespace std::literals;

namespace {

// SchemaLoader reads the schema from a file, so write each test schema to a scratch file in the
// working directory and return the error message from loading it (empty if it loaded).
std::string loadSchemaError(std::string_view testName, std::string_view schema)
{
	const auto schemaPath = "schemaloader_"s + std::string { testName } + ".graphql"s;

	{
		std::ofstream schemaFile(schemaPath, std::ios::binary | std::ios::trunc);

		schemaFile << schema;
	}

	std::string error;

	try
	{
		generator::SchemaLoader loader({ schemaPath, "Test", "test" });
	}
	catch (const std::exception& ex)
	{
		error = ex.what();
	}

	std::remove(schemaPath.c_str());

	return error;
}

} // namespace

TEST(SchemaLoaderCase, ObjectTypeArgumentSuggestsInputType)
{
	const auto error = loadSchemaError("ObjectTypeArgument", R"gql(
type ContactMethod {
	name: String
}

type Contact {
	id: ID
}

type Query {
	getContactsByContactMethod(search: ContactMethod): [Contact]
}
)gql"sv);

	EXPECT_EQ(
		"Invalid argument type: ContactMethod line: 11 column: 29 (ContactMethod is an object "
		"type, "
		"but arguments and input fields must be a scalar, enum, or input type; declare an input "
		"type to use here instead)",
		error);
}

TEST(SchemaLoaderCase, InterfaceTypeArgumentSuggestsInputType)
{
	const auto error = loadSchemaError("InterfaceTypeArgument", R"gql(
interface Node {
	id: ID!
}

type Thing implements Node {
	id: ID!
}

type Query {
	node(match: Node): Thing
}
)gql"sv);

	EXPECT_EQ("Invalid argument type: Node line: 11 column: 7 (Node is an interface type, but "
			  "arguments and input fields must be a scalar, enum, or input type; declare an input "
			  "type to use here instead)",
		error);
}

TEST(SchemaLoaderCase, UnionTypeArgumentSuggestsInputType)
{
	const auto error = loadSchemaError("UnionTypeArgument", R"gql(
type A {
	a: Int
}

type B {
	b: Int
}

union AorB = A | B

type Query {
	find(matches: [AorB!]): A
}
)gql"sv);

	EXPECT_EQ("Invalid argument type: AorB line: 13 column: 7 (AorB is a union type, but "
			  "arguments and input fields must be a scalar, enum, or input type; declare an input "
			  "type to use here instead)",
		error);
}

TEST(SchemaLoaderCase, ObjectTypeInputFieldSuggestsInputType)
{
	const auto error = loadSchemaError("ObjectTypeInputField", R"gql(
type Contact {
	id: ID
}

input ContactFilter {
	contact: Contact
}

type Query {
	contacts(filter: ContactFilter): [Contact]
}
)gql"sv);

	EXPECT_EQ(
		"Invalid argument type: Contact line: 7 column: 2 (Contact is an object type, but "
		"arguments and input fields must be a scalar, enum, or input type; declare an input type "
		"to use here instead)",
		error);
}

TEST(SchemaLoaderCase, InputTypeArgumentIsValid)
{
	const auto error = loadSchemaError("InputTypeArgument", R"gql(
input ContactMethodInput {
	name: String
}

type Contact {
	id: ID
}

type Query {
	getContactsByContactMethod(search: ContactMethodInput): [Contact]
}
)gql"sv);

	EXPECT_TRUE(error.empty()) << error;
}
