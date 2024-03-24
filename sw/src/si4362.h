

//------------SI4362_init------------
// Initializes the SI4362 Receiver Chip and SSI1
// Input: none
// Output: none
void si4362_init(void);

//------------SI4362_init------------
// Places SI4362 into standby mode
// Input: none
// Output: none
void si4362_standby(void);

//------------SI4362_wake------------
// Shifts SI4362 out of standby mode 
// Input: none
// Output: none
void si4362_wake(void);

void si4362_powerup(void);