use serialport::{self};
use std::io::{self, Write};
use std::thread;
use std::time::{Duration, Instant};
use std::fmt;

#[repr(C, packed)]
#[derive(Clone, Copy)]
struct SendData {
    rpm_max: u16,
    rpm_limit: u16,
    rpm: u16,
    gear_max: u8,
    gear: u8,
    speed: f32,
}

impl fmt::Display for SendData {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        let rpm_max = self.rpm_max;
        let rpm_limit = self.rpm_limit;
        let rpm = self.rpm;
        let gear_max = self.gear_max;
        let gear = self.gear;
        let speed = self.speed;
        
        write!(f, "RPM_MAX={}, RPM_LIMIT={}, GEAR_MAX={}  -  RPM={}, GEAR={}, SPEED={:.1}km/h",
            rpm_max, rpm_limit, gear_max, rpm, gear, speed)
    }
}

static mut TELEMETRY: SendData = SendData {
    rpm_max: 8000,
    rpm_limit: 6000,
    rpm: 1000,
    gear_max: 5,
    gear: 1,
    speed: 0.0,
};

const PORT_NAME: &str = "/dev/ttyACM0"; // MUDAR: Use a porta COM do seu Arduino (ex: "COM3" ou "COM4" ou "/dev/ttyACM0")
const BAUD_RATE: u32 = 115200; 
const SEND_PERIOD: u64 = 200;
const DELAY_RETRY_CONNECTION: u64 = 2000;

fn read_telemetry() -> SendData {
    unsafe {
        TELEMETRY.rpm += 75;
        TELEMETRY.speed += 0.5;

        if TELEMETRY.rpm > TELEMETRY.rpm_max {
            TELEMETRY.rpm = 3000;
            TELEMETRY.gear += 1;
            
            if TELEMETRY.gear > TELEMETRY.gear_max {
                TELEMETRY.rpm = 1000;
                TELEMETRY.speed = 0.0;
                TELEMETRY.gear = 1;
            }
        }
        
        TELEMETRY
    }
}

fn write_telemetry_loop() {
    let delay = Duration::from_millis(50);
    let send_period = Duration::from_millis(SEND_PERIOD);
    let mut last_sent_time = Instant::now();
    let port = serialport::new(PORT_NAME, BAUD_RATE)
        .timeout(Duration::from_millis(1000))
        .open();

    match port {
        Ok(mut port) => {
            println!("Porta serial {} aberta com sucesso. Enviando dados...", PORT_NAME);

            loop {
                let data = read_telemetry();
                
                if last_sent_time.elapsed() >= send_period {
                    last_sent_time = Instant::now();
                    
                    let bytes = unsafe {
                        std::slice::from_raw_parts(
                            &data as *const SendData as *const u8,
                            std::mem::size_of::<SendData>(),
                        )
                    };
                    
                    match port.write_all(bytes) {
                        Ok(_) => {
                            println!("[SENT] {}", data);
                        },
                        Err(e) => {
                            eprintln!("Erro ao escrever na porta serial: {}", e);
                            break; 
                        }
                    }
                }
                
                thread::sleep(delay);
            }
        },
        Err(e) => {
            eprintln!("Erro ao abrir a porta serial {}: {}", PORT_NAME, e);
            eprintln!("Verifique se o nome da porta e o baud rate ({}) estão corretos.", BAUD_RATE);
            thread::sleep(Duration::from_millis(DELAY_RETRY_CONNECTION));
        }
    }
}

fn main() -> io::Result<()> {
    loop {
        write_telemetry_loop();
    }
}