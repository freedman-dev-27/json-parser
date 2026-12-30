# JSON Parser — System Requirements

## 1. System Overview

The system shall provide a general-purpose JSON parsing library written in C17.

The library shall allow client applications to parse JSON documents, access their contents programmatically and receive meaningful errors when parsing fails.

The library shall be implemented without external JSON parsing dependencies.

## 2. Functional Requirements

### 2.1. JSON Parsing

The library shall support all six JSON data types:

- Object
- Array
- String
- Number
- Boolean
- Null

The library shall support nested JSON structures and allow any valid JSON value at the document root.

### 2.2. Data Access

The library shall provide a public API that allows clients to:

- Determine the type of a JSON value.
- Retrieve primitive values.
- Access object members by key.
- Access array elements by index.
- Retrieve the number of elements in a container.
- Distinguish missing members from explicit JSON `null` values.

### 2.3. Error Handling

The library shall detect malformed JSON documents and report meaningful parsing errors.

The library shall handle memory allocation failures and release all resources acquired during unsuccessful parsing.

## 3. Input Requirements

The library shall accept a read-only input buffer together with its length in bytes.

The input shall be independent of its original data source.

Supported usage scenarios include:

- Local configuration files.
- HTTP API responses.
- In-memory strings.
- Other sources providing JSON text.

Reading files, performing network operations and acquiring input data are the responsibility of the client application.

The input buffer shall not require null termination.

## 4. Expected Workload

The primary use cases are configuration files and HTTP API responses.

| Document size | Expected range |
| --- | --- |
| Typical | 1–100 KB |
| Occasional | Up to 10 MB |
| Maximum expected | 100 MB |

Most JSON objects are expected to contain 5–20 members.

The application environment is assumed to have sufficient memory to load the entire document before parsing.

Streaming support is not required for the initial version.

## 5. Memory Management

The client retains ownership of the input buffer.

The parser shall borrow the input buffer only for the duration of the parsing operation.

The parsed document shall be independent of the original input buffer.

The client shall be able to release the input buffer immediately after parsing completes.

The library shall provide a single destruction operation that releases all resources owned by the parsed document.

References obtained through accessor functions shall remain valid until the document is destroyed.

## 6. Document Mutability

Successfully parsed documents shall be immutable.

The public API shall provide read-only access to the parsed document and hide internal data structures from the client application.

## 7. Non-Functional Requirements

The following quality attributes are listed in descending order of priority:

1. Correctness
2. Memory safety
3. Ease of use
4. Maintainability
5. Performance

The library shall avoid memory leaks, invalid memory accesses, double frees and other forms of undefined behavior.

Performance optimizations shall be justified through measurement and benchmarking.

No specific throughput or latency targets have been established for the initial version.

## 8. Out of Scope — Initial Version

- File and network I/O.
- Streaming and incremental parsing.
- Modification of parsed documents.
- JSON serialization.
- JSON Schema validation.
- Non-standard JSON extensions.
