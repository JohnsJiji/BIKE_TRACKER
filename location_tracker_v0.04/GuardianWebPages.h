/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Guardian Web Pages Template Layouts (Map Extension)
Version : 0.6.5
--------------------------------------------------
*/

#ifndef GUARDIAN_WEB_PAGES_H
#define GUARDIAN_WEB_PAGES_H

#include <Arduino.h>

// Live Log Terminal Interface View CSS Rules
const char HTTP_LOGS_STYLE[] PROGMEM = 
    "<style>"
    "body{font-family:monospace;background:#151515;color:#e5e5e5;padding:25px;margin:0;}"
    ".wrap{max-width:900px;margin:auto;}"
    ".bar{margin-bottom:20px;display:flex;gap:12px;}"
    ".btn{padding:10px 20px;background:#1a73e8;color:#fff;border:0;border-radius:4px;cursor:pointer;font-weight:bold;text-decoration:none;font-size:13px;}"
    ".console{background:#000;border:1px solid #333;padding:18px;height:500px;overflow-y:auto;border-radius:8px;font-size:13px;line-height:1.6;box-shadow:inset 0 0 10px rgba(0,0,0,0.8);}"
    ".ln{margin-bottom:5px;white-space:pre-wrap;border-bottom:1px solid #111;padding-bottom:2px;}"
    ".DEBUG{color:#666;} .INFO{color:#4caf50;} .WARN{color:#ff9800;} .ERROR{color:#f44336;font-weight:bold;}"
    "</style>";

// Central Telemetry Framework Dashboard Page Structural CSS Rules with Map Container
const char HTTP_STYLE_TEMPLATE[] PROGMEM = 
    "<style>"
    "body{font-family:Arial,sans-serif;background:#f2f2f2;margin:0;padding:10px;}"
    ".card{max-width:550px;margin:auto;background:white;padding:20px;border-radius:12px;box-shadow:0 2px 8px rgba(0,0,0,.15);}"
    "h1{margin-top:0;margin-bottom:5px;font-size:24px;} h3{margin-top:15px;margin-bottom:8px;border-bottom:2px solid #1976d2;padding-bottom:3px;font-size:16px;color:#111;}"
    ".row{padding:6px 0;border-bottom:1px solid #eee;display:flex;justify-content:between;font-size:14px;}"
    ".label{font-weight:bold;color:#555;}"
    ".button{display:block;padding:12px;margin-top:10px;background:#1976d2;color:white;text-decoration:none;text-align:center;border-radius:6px;font-weight:bold;font-size:14px;}"
    "input{width:100%;box-sizing:border-box;padding:12px;margin:8px 0 15px;border:1px solid #ccc;border-radius:6px;}"
    "button{width:100%;padding:12px;border:0;border-radius:6px;background:#1976d2;color:white;font-size:16px;margin-top:5px;font-weight:bold;}"
    ".clear{background:#d32f2f;}.status{padding:10px;background:#eee;border-radius:6px;margin-bottom:15px;}.back{display:block;margin-top:15px;text-align:center;}"
    "#map{width:100%;height:300px;margin-top:12px;border-radius:8px;border:1px solid #ccc;background:#ddd;}"
    "</style>";

// Standalone SD Card Track Log Management Page Layout Table CSS Rules
const char HTTP_TRIPS_TEMPLATE[] PROGMEM = 
    "<style>"
    "table{width:100%;border-collapse:collapse;margin:15px 0;font-size:14px;}"
    "th,td{padding:10px;text-align:left;border-bottom:1px solid #ddd;}"
    "th{background:#f4f4f4;font-weight:bold;}"
    ".actions-cell{display:flex;gap:8px;}"
    ".action-btn{padding:4px 8px;border-radius:4px;color:white;text-decoration:none;font-size:12px;font-weight:bold;}"
    ".dl-btn{background:#2e7d32;} .del-btn{background:#c62828;border:none;cursor:pointer;}"
    "</style>";

#endif // GUARDIAN_WEB_PAGES_H
