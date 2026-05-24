#!/bin/bash
# Test the CYD Dashboard API
# Run this to verify the server is working correctly

SERVER_URL="${SERVER_URL:-http://localhost:5000}"

echo "=== CYD Dashboard API Test ==="
echo "Server: $SERVER_URL"
echo ""

# Health check
echo "1. Health Check:"
curl -s "$SERVER_URL/api/health" | python3 -m json.tool
echo ""

# Metrics
echo "2. System Metrics:"
curl -s "$SERVER_URL/api/metrics" | python3 -m json.tool
echo ""

# Containers
echo "3. Docker Containers:"
curl -s "$SERVER_URL/api/containers" | python3 -m json.tool
echo ""

# Status Messages
echo "4. Status Messages:"
curl -s "$SERVER_URL/api/status" | python3 -m json.tool
echo ""

# Config
echo "5. Button Configuration:"
curl -s "$SERVER_URL/api/config" | python3 -m json.tool
echo ""

# Full Dashboard
echo "6. Full Dashboard Data:"
curl -s "$SERVER_URL/api/dashboard" | python3 -m json.tool | head -50
echo "..."
echo ""

echo "=== Test Complete ==="
