from typing import Dict, Any
import time

# In-memory storage for IoT data (could be moved to Supabase later)
iot_state = {
    "footfall_count": 0,
    "weight": 5000.0,
    "last_updated": 0,
    "sensor_status": "Offline",
    "alerts": []
}

def update_iot_data(data: Dict[str, Any]):
    global iot_state
    iot_state["footfall_count"] = data.get("footfall", data.get("value", iot_state["footfall_count"]))
    iot_state["weight"] = data.get("weight", iot_state["weight"])
    iot_state["last_updated"] = time.time()
    iot_state["sensor_status"] = "Online"
    
    # Inventory Alert Logic
    if iot_state["weight"] < 1000:
        iot_state["alerts"].append("SYSTEM ALERT: Critical Inventory Depletion (Below 1kg)")
    
    if iot_state["footfall_count"] > 100:
        iot_state["alerts"].append("Node Alpha: High footfall threshold exceeded")

def get_footfall_sentiment():
    count = iot_state["footfall_count"]
    if count > 100:
        return "CRITICAL SURGE", "Strongly Bullish (Demand exceeds supply)"
    elif count > 50:
        return "HIGH TRAFFIC", "Bullish (Strong retail momentum)"
    elif count > 10:
        return "MODERATE", "Stable (Baseline consumer activity)"
    else:
        return "LOW", "Quiet (Limited physical signal)"

def get_iot_summary():
    sentiment_label, sentiment_desc = get_footfall_sentiment()
    return {
        **iot_state,
        "sentiment_label": sentiment_label,
        "sentiment_description": sentiment_desc
    }
