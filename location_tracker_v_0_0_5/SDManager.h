#ifndef SDMANAGER_H
#define SDMANAGER_H

class SDManager
{
public:
    bool begin();
    void info();

private:
    void createFolders();
};

extern SDManager sdManager;

#endif