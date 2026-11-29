import argparse
import csv
import signal
import sys
import time
from datetime import datetime, timezone
from pathlib import Path
import serial

IDLE_TIMEOUT = 10.0
BACKUP_TIME = 60.0


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Listen on a UART port and record beacons separated by 10s of silence."
    )
    parser.add_argument(
        "-p",
        "--port",
        required=True,
        help="UART device path or COM port (e.g., /dev/ttyUSB0 or COM3)",
    )
    parser.add_argument(
        "-b",
        "--baudrate",
        type=int,
        default=115200,
        help="Baud rate (default: 115200)",
    )
    parser.add_argument(
        "-o",
        "--output",
        type=Path,
        default=Path("data/beacons.csv"),
        help="Output CSV file path (default: data/beacons.csv)",
    )
    parser.add_argument(
        "--timeout",
        type=float,
        default=IDLE_TIMEOUT,
        help="Seconds of silence marking end of beacon (default: 10.0)",
    )
    parser.add_argument(
        "--backup",
        type=float,
        default=BACKUP_TIME,
        help="Minutes after which a backup will becreated (default: 60)",
    )
    return parser.parse_args()

def backup_csv(csv_path: str) -> None:
    source = Path(csv_path)
    now_str = datetime.now().strftime("%Y%m%d_%H%M%S")
    dest_path = source.with_name(f"{source.stem}_{now_str}{source.suffix}")

    with open(source, "rb") as src, open(dest_path, "wb") as dst:
        dst.write(src.read())
        
    print(f"Created backup of beacon csv {dest_path}")


def write_beacon(
    writer: csv.writer,
    file_handle,
    start_time: datetime,
    buffer: bytearray,
) -> None:
    writer.writerow(
        [
            start_time.isoformat(),
            len(buffer),
            buffer.hex(),
        ]
    )
    file_handle.flush()


def listen(args: argparse.Namespace) -> bool:
    running = True

    def handle_stop(_signum, _frame) -> None:
        nonlocal running
        running = False

    signal.signal(signal.SIGINT, handle_stop)
    signal.signal(signal.SIGTERM, handle_stop)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    file_exists = args.output.exists() and args.output.stat().st_size > 0

    buffer = bytearray()
    beacon_start: datetime | None = None
    last_byte_time: float | None = None

    with (
        args.output.open("a", newline="", encoding="utf-8") as csv_file,
        serial.Serial(
            port=args.port,
            baudrate=args.baudrate,
            timeout=0.1,
        ) as ser,
    ):
        writer = csv.writer(csv_file)
        if not file_exists:
            writer.writerow(["timestamp", "byte_count", "data_hex"])
            csv_file.flush()

        print(
            f"Listening on {args.port} @ {args.baudrate} baud "
            f"(idle timeout: {args.timeout}s). Writing to {args.output}..."
        )
        
        last_backup = time.monotonic()

        while running:
            chunk = ser.read(ser.in_waiting or 1)
            now_mono = time.monotonic()

            if chunk:
                if not buffer:
                    beacon_start = datetime.now(timezone.utc)
                buffer.extend(chunk)
                last_byte_time = now_mono
            elif buffer and last_byte_time is not None:
                if (now_mono - last_byte_time) >= args.timeout:
                    assert beacon_start is not None
                    write_beacon(writer, csv_file, beacon_start, buffer)
                    print(
                        f"Saved beacon at {beacon_start.isoformat()} ({len(buffer)} bytes)"
                    )
                    buffer.clear()
                    beacon_start = None
                    last_byte_time = None
                    
            if(now_mono - last_backup) >= (args.backup * 60):
                backup_csv(args.output)
                last_backup = now_mono
                        

        # Flush an in-progress beacon if interrupted with Ctrl+C
        if buffer and beacon_start is not None:
            write_beacon(writer, csv_file, beacon_start, buffer)
            print(f"\nFlushed partial beacon ({len(buffer)} bytes) before exit.")
            
    return False


def main() -> None:
    args = parse_args()
    running = True
    while(running):
        try:
            running = listen(args)
        except serial.SerialException as exc:
            print(f"Serial error: {exc}", file=sys.stderr)


if __name__ == "__main__":
    main()