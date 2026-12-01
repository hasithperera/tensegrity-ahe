# tensegrity-ahe

Tensegrity strut and gait control systems build for the Clemson Tensegrity challange team Casuals. More general documnetation can be found [here](https://github.com/hasithperera/Tensegrity-casuals-docs)

- `src/main.cpp`: Arduino nano 33 firmware
- `src/main.py` : Manual controller with text user interface
- `src/predic_state.py` : MQTT data logger
- `src/test_move.py` : Programmed gait
- `src/gait_ahe.gait` : Final gait file


## Highlevel architecture diagrams

Add images after the presentation

## Todo

- [x] Wifi config
- [x] UDP data Rx and decode
- [x] Motor interface
    - [x] PWM generation 
    - [x] ISR config
    - [x] PID loop and length calibration
- [x] MQTT High speed data 
    - [x] Acceleration
    - [x] PID data
- [ ] Battery meter config



