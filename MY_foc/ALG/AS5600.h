#ifndef AS5600_H
#define AS5600_H

#define AS5600_SLAVE_ADDRESS 	(0x36<<1)
#define addr_in 0x0c

void AS5600_init(void);
float GetAngle_NoTrack(void);
float GetAngle(void);
float GetVelocity(void);
float _electricalAngle(void); 

#endif
