#!/bin/bash
#
# run_tests.sh - Comprehensive Test Suite for File Server
#
# Stage 3: TCP socket-based server tests
#
# Usage: ./tests/run_tests.sh

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Paths
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
SERVER="$PROJECT_DIR/fs_server"
CLIENT="$PROJECT_DIR/fs_client"
STORAGE="$PROJECT_DIR/storage"

# Counters
PASSED=0
FAILED=0
TOTAL=0

# Server PID
SERVER_PID=""

# Cleanup function
cleanup() {
    echo -e "\n${YELLOW}Cleaning up...${NC}"
    if [ -n "$SERVER_PID" ] && kill -0 "$SERVER_PID" 2>/dev/null; then
        echo "quit" | timeout 5 "$CLIENT" >/dev/null 2>&1
        sleep 1
        kill -9 "$SERVER_PID" 2>/dev/null
    fi
    pkill -9 fs_server 2>/dev/null
}
trap cleanup EXIT

# Run a test
run_test() {
    local id="$1"
    local desc="$2"
    local input="$3"
    local expected="$4"
    
    TOTAL=$((TOTAL + 1))
    
    output=$(echo -e "$input" | timeout 10 "$CLIENT" 2>&1)
    
    if echo "$output" | grep -q "$expected"; then
        echo -e "${GREEN}[PASS]${NC} $id: $desc"
        PASSED=$((PASSED + 1))
        return 0
    else
        echo -e "${RED}[FAIL]${NC} $id: $desc"
        echo "       Expected: $expected"
        echo "       Got: $(echo "$output" | head -3 | tr '\n' ' ')"
        FAILED=$((FAILED + 1))
        return 1
    fi
}

# Start server helper
start_server() {
    pkill -9 fs_server 2>/dev/null
    sleep 1
    # Use --foreground for testing so we can track the PID
    "$SERVER" --foreground >/dev/null 2>&1 &
    SERVER_PID=$!
    sleep 2
    if ! kill -0 "$SERVER_PID" 2>/dev/null; then
        echo -e "${RED}ERROR: Server failed to start${NC}"
        exit 1
    fi
}

# Header
echo "========================================"
echo "  File Server - Complete Test Suite"
echo "  Stage 4: Multi-threaded TCP Server"
echo "========================================"
echo ""

# Check binaries exist
if [ ! -f "$SERVER" ] || [ ! -f "$CLIENT" ]; then
    echo -e "${RED}ERROR: Build first with 'make'${NC}"
    exit 1
fi

# Clean start
echo -e "${YELLOW}Setting up test environment...${NC}"
pkill -9 fs_server 2>/dev/null
rm -rf "$STORAGE"/*
sleep 1

# Start server
echo -e "${YELLOW}Starting TCP server on port 9090...${NC}"
start_server
echo -e "${GREEN}Server running (PID: $SERVER_PID)${NC}"
echo ""

# ============================================================
# PHASE 1: CORE FUNCTIONALITY TESTS
# ============================================================

echo -e "${YELLOW}=== Core: LIST Command ===${NC}"
run_test "T01" "LIST empty directory" "list\nexit" "no files"

echo ""
echo -e "${YELLOW}=== Core: WRITE Command ===${NC}"
run_test "T02" "WRITE new file" "write test1.txt\nHello World\nEOF\nexit" "wrote file"
run_test "T03" "WRITE another file" "write test2.txt\nSecond file\nLine two\nEOF\nexit" "wrote file"
run_test "T04" "WRITE empty content" "write empty.txt\nEOF\nexit" "wrote file"
run_test "T05" "WRITE overwrites existing" "write test1.txt\nOverwritten\nEOF\nexit" "wrote file"

echo ""
echo -e "${YELLOW}=== Core: LIST with Files ===${NC}"
run_test "T06" "LIST shows files" "list\nexit" "test1.txt"
run_test "T07" "LIST shows multiple files" "list\nexit" "test2.txt"

echo ""
echo -e "${YELLOW}=== Core: READ Command ===${NC}"
run_test "T08" "READ existing file" "read test1.txt\nexit" "Overwritten"
run_test "T09" "READ multi-line file" "read test2.txt\nexit" "Second file"
run_test "T10" "READ empty file" "read empty.txt\nexit" "OK"

echo ""
echo -e "${YELLOW}=== Core: INFO Command ===${NC}"
run_test "T11" "INFO shows size" "info test1.txt\nexit" "size:"
run_test "T12" "INFO shows mtime" "info test2.txt\nexit" "mtime:"

echo ""
echo -e "${YELLOW}=== Core: DELETE Command ===${NC}"
run_test "T13" "DELETE existing file" "delete test1.txt\nexit" "deleted"
run_test "T14" "LIST after delete" "list\nexit" "test2.txt"
run_test "T15" "DELETE another file" "delete test2.txt\nexit" "deleted"
run_test "T16" "DELETE last file" "delete empty.txt\nexit" "deleted"
run_test "T17" "LIST empty after deletes" "list\nexit" "no files"

echo ""
echo -e "${YELLOW}=== Core: HELP Command ===${NC}"
run_test "T18" "HELP shows LIST" "help\nexit" "LIST"
run_test "T19" "HELP shows READ" "help\nexit" "READ"
run_test "T20" "HELP shows WRITE" "help\nexit" "WRITE"

echo ""
echo -e "${YELLOW}=== Core: Case Insensitivity ===${NC}"
run_test "T21" "lowercase list" "list\nexit" "no files"
run_test "T22" "mixed case List" "List\nexit" "no files"
run_test "T23" "uppercase LIST" "LIST\nexit" "no files"

# ============================================================
# ERROR HANDLING
# ============================================================

echo ""
echo -e "${YELLOW}=== Error Handling ===${NC}"
run_test "T24" "READ non-existent file" "read missing.txt\nexit" "ERROR"
run_test "T25" "DELETE non-existent file" "delete missing.txt\nexit" "ERROR"
run_test "T26" "INFO non-existent file" "info missing.txt\nexit" "ERROR"
run_test "T27" "Invalid command" "invalidcmd\nexit" "invalid"
run_test "T28" "READ without filename" "read\nexit" "invalid"
run_test "T29" "WRITE without filename" "write\nexit" "invalid"
run_test "T30" "DELETE without filename" "delete\nexit" "invalid"

echo ""
echo -e "${YELLOW}=== Security ===${NC}"
run_test "T31" "Path traversal READ" "read ../etc/passwd\nexit" "invalid"
run_test "T32" "Path traversal WRITE" "write ../test.txt\ntest\nEOF\nexit" "invalid"
run_test "T33" "Path traversal DELETE" "delete ../test.txt\nexit" "invalid"
run_test "T34" "Hidden file READ" "read .hidden\nexit" "invalid"
run_test "T35" "Hidden file WRITE" "write .hidden\ntest\nEOF\nexit" "invalid"

# ============================================================
# TCP SPECIFIC TESTS
# ============================================================

echo ""
echo -e "${YELLOW}=== TCP: Full Workflow ===${NC}"
run_test "T36" "Workflow: create file" "write workflow.txt\nWorkflow test\nEOF\nexit" "wrote file"
run_test "T37" "Workflow: list shows file" "list\nexit" "workflow.txt"
run_test "T38" "Workflow: read file" "read workflow.txt\nexit" "Workflow test"
run_test "T39" "Workflow: get info" "info workflow.txt\nexit" "size:"
run_test "T40" "Workflow: delete file" "delete workflow.txt\nexit" "deleted"
run_test "T41" "Workflow: list empty" "list\nexit" "no files"

echo ""
echo -e "${YELLOW}=== Concurrent: Multiple Files ===${NC}"
echo -e "write a.txt\nFile A\nEOF\nexit" | timeout 5 "$CLIENT" >/dev/null 2>&1
echo -e "write b.txt\nFile B\nEOF\nexit" | timeout 5 "$CLIENT" >/dev/null 2>&1
echo -e "write c.txt\nFile C\nEOF\nexit" | timeout 5 "$CLIENT" >/dev/null 2>&1
TOTAL=$((TOTAL + 1))
output=$(echo -e "list\nexit" | timeout 5 "$CLIENT" 2>&1)
if echo "$output" | grep -q "a.txt" && echo "$output" | grep -q "b.txt" && echo "$output" | grep -q "c.txt"; then
    echo -e "${GREEN}[PASS]${NC} T42: Multiple files listed"
    PASSED=$((PASSED + 1))
else
    echo -e "${RED}[FAIL]${NC} T42: Multiple files listed"
    FAILED=$((FAILED + 1))
fi

# Cleanup test files
echo -e "delete a.txt\ndelete b.txt\ndelete c.txt\nexit" | timeout 5 "$CLIENT" >/dev/null 2>&1

echo ""
echo -e "${YELLOW}=== Concurrent: Parallel Clients ===${NC}"
# Test concurrent writes from multiple clients
(echo -e "write para.txt\nParallel A\nEOF\nexit" | timeout 10 "$CLIENT") &
PID1=$!
(echo -e "write parb.txt\nParallel B\nEOF\nexit" | timeout 10 "$CLIENT") &
PID2=$!
wait $PID1 $PID2 2>/dev/null
sleep 1

TOTAL=$((TOTAL + 1))
output=$(echo -e "list\nexit" | timeout 10 "$CLIENT" 2>&1)
if echo "$output" | grep -q "para.txt" && echo "$output" | grep -q "parb.txt"; then
    echo -e "${GREEN}[PASS]${NC} T43: Concurrent clients create files"
    PASSED=$((PASSED + 1))
else
    echo -e "${RED}[FAIL]${NC} T43: Concurrent clients create files"
    echo "       Got: $(echo "$output" | tr '\n' ' ')"
    FAILED=$((FAILED + 1))
fi

# Cleanup
echo -e "delete para.txt\ndelete parb.txt\nexit" | timeout 5 "$CLIENT" >/dev/null 2>&1

# ============================================================
# SERVER SHUTDOWN
# ============================================================

echo ""
echo -e "${YELLOW}=== Client Disconnect ===${NC}"
run_test "T44" "QUIT disconnects client" "quit" "Goodbye"

echo ""
echo -e "${YELLOW}=== Server Shutdown ===${NC}"
run_test "T45" "SHUTDOWN command" "shutdown" "Bye"

sleep 2
TOTAL=$((TOTAL + 1))
if ! kill -0 "$SERVER_PID" 2>/dev/null; then
    echo -e "${GREEN}[PASS]${NC} T46: Server process terminated"
    PASSED=$((PASSED + 1))
    SERVER_PID=""
else
    echo -e "${RED}[FAIL]${NC} T46: Server process terminated"
    FAILED=$((FAILED + 1))
fi

# Test that client cannot connect after server stops
TOTAL=$((TOTAL + 1))
output=$(timeout 3 "$CLIENT" 2>&1 <<< "list")
if echo "$output" | grep -q "Cannot connect"; then
    echo -e "${GREEN}[PASS]${NC} T47: Client detects server down"
    PASSED=$((PASSED + 1))
else
    echo -e "${RED}[FAIL]${NC} T47: Client detects server down"
    FAILED=$((FAILED + 1))
fi

# ============================================================
# SUMMARY
# ============================================================

echo ""
echo "========================================"
echo "  TEST RESULTS"
echo "========================================"
echo -e "  Total:  $TOTAL"
echo -e "  ${GREEN}Passed: $PASSED${NC}"
echo -e "  ${RED}Failed: $FAILED${NC}"
echo ""

if [ $FAILED -eq 0 ]; then
    echo -e "${GREEN}All tests passed!${NC}"
    exit 0
else
    echo -e "${RED}$FAILED test(s) failed${NC}"
    exit 1
fi
