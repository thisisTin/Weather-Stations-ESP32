import unittest
from bridge import snapshot

def port(value, age=300, status="ok"):
    return dict(value=value, age=age, status=status)

class BridgeTest(unittest.TestCase):
    def test_valid(self):
        for s in range(451):
            state = snapshot({"ports":[port(s), port(288)]})
            self.assertEqual(state["status"], "online")
            self.assertEqual(state["speed_ms"], s / 10)
            self.assertEqual(state["direction_deg"], 288)
            self.assertEqual(state["beaufort"], sum(s > high for high in [2,15,33,54,79,107,138,171,207,244,284,326]))

    def test_missing(self):
        for p in [port(451), port(None), port(0,2500), port(1,status="timeout"), {}, None]:
            state = snapshot({"ports":[p,port(0)]})
            self.assertEqual(state["status"], "partial")
            self.assertIsNone(state["speed_ms"])
            self.assertIsNone(state["beaufort"])
            self.assertEqual(state["direction_deg"],0)
        self.assertEqual(snapshot(None)["status"], "offline")
        self.assertEqual(snapshot({"ports":[port(None),port(361)]})["status"], "no_data")

if __name__ == "__main__":
    unittest.main()
