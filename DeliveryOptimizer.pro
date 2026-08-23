QT += core gui widgets
TARGET = DeliveryOptimizer
TEMPLATE = app
CONFIG += c++17

SOURCES += \
    main.cpp \
    DeliveryData.cpp \
    RouteCalculator.cpp \
    DeliveryMapView.cpp \
    DeliveryPlannerWindow.cpp \
    Visualization.cpp \
    DijkstraVisualizer.cpp

HEADERS += \
    Theme.h \
    DeliveryData.h \
    RouteCalculator.h \
    DeliveryMapView.h \
    DeliveryPlannerWindow.h \
    Visualization.h \
    DijkstraVisualizer.h
