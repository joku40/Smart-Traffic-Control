#!/usr/bin/env python3

# python "dataset_creation/edge_impulse_uploader.py" listen-button --camera-base-url "http://192.168.2.86" --label car --category auto --test-ratio 0.2 --poll-ms 400 --request-timeout-sec 20 --event-retries 3 --capture-retries 4 --retry-backoff-ms 500
"""
Upload images to Edge Impulse Ingestion API.

Supports:
- files mode: upload local files/folders
- camera mode: fetch JPEG frames directly from ESP32 CameraWebServer /capture
  and upload without saving to disk

CameraWebServer analysis:
- app_httpd.cpp registers GET endpoint at /capture
- we use: http://<esp-ip>/capture
"""

import argparse
import datetime as dt
import json
import mimetypes
import os
import random
import sys
import time
import uuid
from pathlib import Path
from typing import Dict, List, Tuple
from urllib import error, request


API_BASE = "https://ingestion.edgeimpulse.com/api"
SUPPORTED_EXTS = {".jpg", ".jpeg", ".png"}


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Upload to Edge Impulse from files or direct ESP32 camera captures."
    )
    subparsers = parser.add_subparsers(dest="mode", required=True)

    files_parser = subparsers.add_parser("files", help="Upload local image files")
    camera_parser = subparsers.add_parser(
        "camera",
        help="Direct stream from ESP32 CameraWebServer /capture endpoint",
    )
    listener_parser = subparsers.add_parser(
        "listen-button",
        help="Run in background and react to ESP webapp capture button events",
    )

    for p in (files_parser, camera_parser, listener_parser):
        p.add_argument("--api-key", required=False, help="Edge Impulse API key (optional if EI_API_KEY in env/.env)")
        p.add_argument(
            "--category",
            choices=("training", "testing", "auto"),
            default="training",
            help="Target dataset split in Edge Impulse; use 'auto' to split train/test",
        )
        p.add_argument(
            "--label",
            default=None,
            help="Optional class label (e.g. car). If omitted, EI infers from filename.",
        )
        p.add_argument(
            "--metadata-json",
            default=None,
            help='Optional metadata JSON object, e.g. \'{"cam":"A_NORD","light":"day"}\'',
        )
        p.add_argument(
            "--disallow-duplicates",
            action="store_true",
            help="Tell Edge Impulse to reject duplicates by hash",
        )
        p.add_argument(
            "--add-date-id",
            action="store_true",
            help="Let Edge Impulse append a date-based unique suffix",
        )
        p.add_argument(
            "--dry-run",
            action="store_true",
            help="Print actions only, no upload",
        )
        p.add_argument(
            "--test-ratio",
            type=float,
            default=0.2,
            help="Used only with --category auto; probability for testing split (0.0-1.0)",
        )
        p.add_argument(
            "--split-seed",
            type=int,
            default=42,
            help="Used only with --category auto to make split reproducible",
        )

    files_parser.add_argument(
        "--source",
        required=True,
        help="File or directory containing images",
    )
    files_parser.add_argument(
        "--recursive",
        action="store_true",
        help="Scan source directory recursively",
    )

    for p in (camera_parser, listener_parser):
        p.add_argument(
            "--camera-base-url",
            required=True,
            help="ESP32 camera base URL, e.g. http://192.168.178.55",
        )
        p.add_argument(
            "--camera-id",
            default="esp32_cam",
            help="Metadata camera identifier",
        )
        p.add_argument(
            "--request-timeout-sec",
            type=int,
            default=20,
            help="HTTP timeout for camera capture and upload",
        )
        p.add_argument(
            "--capture-retries",
            type=int,
            default=3,
            help="Retries for /capture on timeout/errors",
        )
        p.add_argument(
            "--retry-backoff-ms",
            type=int,
            default=400,
            help="Base backoff for retries in ms",
        )

    camera_parser.add_argument(
        "--count",
        type=int,
        default=100,
        help="Number of frames to capture and upload",
    )
    camera_parser.add_argument(
        "--interval-ms",
        type=int,
        default=500,
        help="Delay between captures",
    )
    listener_parser.add_argument(
        "--poll-ms",
        type=int,
        default=350,
        help="Polling interval for /capture_event endpoint",
    )
    listener_parser.add_argument(
        "--max-events",
        type=int,
        default=0,
        help="Stop after N handled events (0 = run forever)",
    )
    listener_parser.add_argument(
        "--event-retries",
        type=int,
        default=2,
        help="Retries for /capture_event polling errors",
    )

    return parser.parse_args()


def collect_files(source: Path, recursive: bool) -> List[Path]:
    if source.is_file():
        return [source] if source.suffix.lower() in SUPPORTED_EXTS else []

    if not source.is_dir():
        return []

    pattern = "**/*" if recursive else "*"
    files = [p for p in source.glob(pattern) if p.is_file() and p.suffix.lower() in SUPPORTED_EXTS]
    return sorted(files)


def build_multipart_body(file_name: str, payload: bytes, field_name: str = "data") -> Tuple[bytes, str]:
    boundary = f"----ei-boundary-{uuid.uuid4().hex}"
    mime_type = mimetypes.guess_type(file_name)[0] or "image/jpeg"

    parts: List[bytes] = []
    parts.append(f"--{boundary}\r\n".encode("utf-8"))
    parts.append(
        (
            f'Content-Disposition: form-data; name="{field_name}"; '
            f'filename="{file_name}"\r\n'
        ).encode("utf-8")
    )
    parts.append(f"Content-Type: {mime_type}\r\n\r\n".encode("utf-8"))
    parts.append(payload)
    parts.append(f"\r\n--{boundary}--\r\n".encode("utf-8"))

    body = b"".join(parts)
    content_type = f"multipart/form-data; boundary={boundary}"
    return body, content_type


def upload_bytes(
    file_name: str,
    payload: bytes,
    api_key: str,
    category: str,
    label: str | None,
    metadata_json: str | None,
    disallow_duplicates: bool,
    add_date_id: bool,
    timeout_sec: int,
) -> Tuple[bool, str]:
    endpoint = f"{API_BASE}/{category}/files"
    body, content_type = build_multipart_body(file_name, payload)

    headers = {
        "x-api-key": api_key,
        "Content-Type": content_type,
    }
    if label:
        headers["x-label"] = label
    if metadata_json:
        headers["x-metadata"] = metadata_json
    if disallow_duplicates:
        headers["x-disallow-duplicates"] = "1"
    if add_date_id:
        headers["x-add-date-id"] = "1"

    req = request.Request(endpoint, data=body, headers=headers, method="POST")

    try:
        with request.urlopen(req, timeout=timeout_sec) as resp:
            raw = resp.read().decode("utf-8", errors="replace")
            # Edge Impulse can return {"success": true} while files[] contain errors.
            try:
                obj = json.loads(raw)
                # Primary API status
                if isinstance(obj, dict) and obj.get("success") is False:
                    return False, raw
                # Per-file status (critical for multipart uploads)
                files = obj.get("files") if isinstance(obj, dict) else None
                if isinstance(files, list) and files:
                    failed = [f for f in files if isinstance(f, dict) and not f.get("success", False)]
                    if failed:
                        return False, raw
            except json.JSONDecodeError:
                # Non-JSON success response; accept transport-level success.
                pass
            return True, raw
    except error.HTTPError as e:
        payload = e.read().decode("utf-8", errors="replace")
        return False, f"HTTP {e.code}: {payload}"
    except Exception as e:  # noqa: BLE001
        return False, str(e)


def validate_metadata_json(metadata_json: str | None) -> None:
    if metadata_json is None:
        return
    try:
        obj = json.loads(metadata_json)
    except json.JSONDecodeError as e:
        raise ValueError(f"Invalid --metadata-json: {e}") from e
    if not isinstance(obj, dict):
        raise ValueError("--metadata-json must be a JSON object")


def merge_metadata(base_json: str | None, extra: Dict[str, object]) -> str:
    merged: Dict[str, object] = {}
    if base_json:
        data = json.loads(base_json)
        if isinstance(data, dict):
            merged.update(data)
    # Edge Impulse metadata values must be strings.
    for k, v in extra.items():
        merged[str(k)] = "" if v is None else str(v)
    return json.dumps(merged, separators=(",", ":"))


def load_dotenv_envvars(start_dir: Path) -> None:
    """
    Load simple KEY=VALUE lines from .env if present.
    Does not overwrite already-defined environment variables.
    """
    env_path = start_dir / ".env"
    if not env_path.exists():
        return
    for raw_line in env_path.read_text(encoding="utf-8").splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        key, value = line.split("=", 1)
        key = key.strip()
        value = value.strip().strip('"').strip("'")
        if key and key not in os.environ:
            os.environ[key] = value


def resolve_api_key(cli_key: str | None) -> str | None:
    if cli_key:
        return cli_key
    return os.environ.get("EI_API_KEY")


def select_category(
    requested_category: str,
    rng: random.Random,
    test_ratio: float,
) -> str:
    if requested_category in ("training", "testing"):
        return requested_category
    if requested_category == "auto":
        return "testing" if rng.random() < test_ratio else "training"
    raise ValueError(f"Unsupported category: {requested_category}")


def fetch_camera_jpeg(
    camera_base_url: str,
    timeout_sec: int,
    source_tag: str | None = None,
) -> Tuple[bool, bytes | str]:
    capture_url = camera_base_url.rstrip("/") + "/capture"
    if source_tag:
        capture_url += f"?source={source_tag}"
    req = request.Request(capture_url, method="GET")
    try:
        with request.urlopen(req, timeout=timeout_sec) as resp:
            content_type = resp.headers.get("Content-Type", "")
            body = resp.read()
            if not body:
                return False, "Camera returned empty payload."
            if "image/jpeg" not in content_type and not body.startswith(b"\xff\xd8"):
                return False, f"Unexpected payload/content-type: {content_type!r}"
            return True, body
    except error.HTTPError as e:
        return False, f"Camera HTTP {e.code}: {e.read().decode('utf-8', errors='replace')}"
    except Exception as e:  # noqa: BLE001
        return False, str(e)


def fetch_capture_event_count(camera_base_url: str, timeout_sec: int) -> Tuple[bool, int | str]:
    event_url = camera_base_url.rstrip("/") + "/capture_event"
    req = request.Request(event_url, method="GET")
    try:
        with request.urlopen(req, timeout=timeout_sec) as resp:
            body = resp.read().decode("utf-8", errors="replace")
            obj = json.loads(body)
            if not isinstance(obj, dict) or "capture_events" not in obj:
                return False, f"Unexpected event payload: {body}"
            try:
                count = int(obj["capture_events"])
            except (TypeError, ValueError):
                return False, f"Invalid capture_events value: {obj['capture_events']!r}"
            return True, count
    except error.HTTPError as e:
        return False, f"Event endpoint HTTP {e.code}: {e.read().decode('utf-8', errors='replace')}"
    except Exception as e:  # noqa: BLE001
        return False, str(e)


def fetch_capture_event_count_with_retries(
    camera_base_url: str,
    timeout_sec: int,
    retries: int,
    backoff_ms: int,
) -> Tuple[bool, int | str]:
    attempts = max(1, retries + 1)
    last_error: str | None = None
    for attempt in range(1, attempts + 1):
        ok, payload = fetch_capture_event_count(camera_base_url, timeout_sec)
        if ok:
            return True, payload
        last_error = str(payload)
        if attempt < attempts:
            time.sleep((backoff_ms * attempt) / 1000.0)
    return False, last_error or "unknown error"


def fetch_camera_jpeg_with_retries(
    camera_base_url: str,
    timeout_sec: int,
    retries: int,
    backoff_ms: int,
    source_tag: str | None = None,
) -> Tuple[bool, bytes | str]:
    attempts = max(1, retries + 1)
    last_error: str | None = None
    for attempt in range(1, attempts + 1):
        ok, payload = fetch_camera_jpeg(camera_base_url, timeout_sec, source_tag=source_tag)
        if ok:
            return True, payload
        last_error = str(payload)
        if attempt < attempts:
            time.sleep((backoff_ms * attempt) / 1000.0)
    return False, last_error or "unknown error"


def run_files_mode(args: argparse.Namespace) -> int:
    if not (0.0 <= args.test_ratio <= 1.0):
        print("[ERROR] --test-ratio must be between 0.0 and 1.0")
        return 2

    source = Path(args.source).expanduser().resolve()
    files = collect_files(source, args.recursive)
    if not files:
        print("[ERROR] No image files found (.jpg/.jpeg/.png).")
        print(f"        Source checked: {source}")
        return 1

    print(f"[INFO] Found {len(files)} file(s) to upload.")
    print(f"[INFO] Category: {args.category}")
    if args.category == "auto":
        print(f"[INFO] Auto split: training={1.0 - args.test_ratio:.2f}, testing={args.test_ratio:.2f}")
    print(f"[INFO] Label: {args.label or '(infer from filename)'}")

    if args.dry_run:
        for p in files:
            print(f"[DRY-RUN] {p}")
        return 0

    ok_count = 0
    fail_count = 0
    rng = random.Random(args.split_seed)
    split_training = 0
    split_testing = 0
    for idx, file_path in enumerate(files, start=1):
        target_category = select_category(args.category, rng, args.test_ratio)
        if target_category == "training":
            split_training += 1
        else:
            split_testing += 1
        print(f"[{idx}/{len(files)}] Uploading {file_path.name} -> {target_category} ... ", end="")
        ok, payload = upload_bytes(
            file_name=file_path.name,
            payload=file_path.read_bytes(),
            api_key=args.api_key,
            category=target_category,
            label=args.label,
            metadata_json=args.metadata_json,
            disallow_duplicates=args.disallow_duplicates,
            add_date_id=args.add_date_id,
            timeout_sec=30,
        )
        if ok:
            ok_count += 1
            print("OK")
        else:
            fail_count += 1
            print("FAILED")
            print(f"         -> {payload}")

    print("\n[SUMMARY]")
    print(f"  Success: {ok_count}")
    print(f"  Failed : {fail_count}")
    if args.category == "auto":
        print(f"  Split  : training={split_training}, testing={split_testing}")
    return 0 if fail_count == 0 else 3


def run_camera_mode(args: argparse.Namespace) -> int:
    if args.count < 1:
        print("[ERROR] --count must be >= 1")
        return 2
    if args.interval_ms < 0:
        print("[ERROR] --interval-ms must be >= 0")
        return 2
    if args.capture_retries < 0:
        print("[ERROR] --capture-retries must be >= 0")
        return 2
    if args.retry_backoff_ms < 0:
        print("[ERROR] --retry-backoff-ms must be >= 0")
        return 2
    if not (0.0 <= args.test_ratio <= 1.0):
        print("[ERROR] --test-ratio must be between 0.0 and 1.0")
        return 2

    camera_base_url = args.camera_base_url.rstrip("/")
    capture_url = camera_base_url + "/capture"
    print("[INFO] Camera mode (direct, no local storage)")
    print(f"[INFO] Camera endpoint: {capture_url}")
    print(f"[INFO] Category: {args.category}")
    if args.category == "auto":
        print(f"[INFO] Auto split: training={1.0 - args.test_ratio:.2f}, testing={args.test_ratio:.2f}")
    print(f"[INFO] Label: {args.label or '(infer from filename)'}")
    print(f"[INFO] Frames: {args.count}")
    print(f"[INFO] Interval: {args.interval_ms} ms")
    print(f"[INFO] Capture retries: {args.capture_retries}")

    if args.dry_run:
        for i in range(1, args.count + 1):
            print(f"[DRY-RUN] capture {capture_url} -> upload frame {i}")
        return 0

    ok_count = 0
    fail_count = 0
    rng = random.Random(args.split_seed)
    split_training = 0
    split_testing = 0
    run_id = dt.datetime.now(dt.UTC).strftime("%Y%m%dT%H%M%SZ")

    for i in range(1, args.count + 1):
        print(f"[{i}/{args.count}] Capture ... ", end="")
        cap_ok, cap_payload = fetch_camera_jpeg_with_retries(
            camera_base_url,
            args.request_timeout_sec,
            args.capture_retries,
            args.retry_backoff_ms,
            source_tag=None,
        )
        if not cap_ok:
            fail_count += 1
            print("FAILED")
            print(f"         -> {cap_payload}")
            if i < args.count and args.interval_ms > 0:
                time.sleep(args.interval_ms / 1000.0)
            continue

        print("OK | Upload ... ", end="")
        target_category = select_category(args.category, rng, args.test_ratio)
        if target_category == "training":
            split_training += 1
        else:
            split_testing += 1
        assert isinstance(cap_payload, (bytes, bytearray))
        file_name = f"{args.camera_id}_{run_id}_{i:05d}.jpg"
        metadata_json = merge_metadata(
            args.metadata_json,
            {
                "camera_id": args.camera_id,
                "frame_index": i,
                "capture_url": capture_url,
                "source": "esp32_camerawebserver_capture",
            },
        )
        up_ok, up_payload = upload_bytes(
            file_name=file_name,
            payload=bytes(cap_payload),
            api_key=args.api_key,
            category=target_category,
            label=args.label,
            metadata_json=metadata_json,
            disallow_duplicates=args.disallow_duplicates,
            add_date_id=args.add_date_id,
            timeout_sec=args.request_timeout_sec,
        )
        if up_ok:
            ok_count += 1
            print("OK")
        else:
            fail_count += 1
            print("FAILED")
            print(f"         -> {up_payload}")

        if i < args.count and args.interval_ms > 0:
            time.sleep(args.interval_ms / 1000.0)

    print("\n[SUMMARY]")
    print(f"  Success: {ok_count}")
    print(f"  Failed : {fail_count}")
    if args.category == "auto":
        print(f"  Split  : training={split_training}, testing={split_testing}")
    return 0 if fail_count == 0 else 3


def run_listener_mode(args: argparse.Namespace) -> int:
    if args.poll_ms < 100:
        print("[ERROR] --poll-ms should be >= 100")
        return 2
    if args.max_events < 0:
        print("[ERROR] --max-events must be >= 0")
        return 2
    if args.event_retries < 0:
        print("[ERROR] --event-retries must be >= 0")
        return 2
    if args.capture_retries < 0:
        print("[ERROR] --capture-retries must be >= 0")
        return 2
    if args.retry_backoff_ms < 0:
        print("[ERROR] --retry-backoff-ms must be >= 0")
        return 2
    if not (0.0 <= args.test_ratio <= 1.0):
        print("[ERROR] --test-ratio must be between 0.0 and 1.0")
        return 2

    camera_base_url = args.camera_base_url.rstrip("/")
    capture_url = camera_base_url + "/capture"
    event_url = camera_base_url + "/capture_event"
    print("[INFO] Listener mode enabled (background-ready)")
    print(f"[INFO] Event endpoint : {event_url}")
    print(f"[INFO] Capture endpoint: {capture_url}")
    print(f"[INFO] Category      : {args.category}")
    if args.category == "auto":
        print(f"[INFO] Auto split    : training={1.0 - args.test_ratio:.2f}, testing={args.test_ratio:.2f}")
    print(f"[INFO] Poll interval : {args.poll_ms} ms")
    print(f"[INFO] Max events    : {args.max_events if args.max_events else 'infinite'}")
    print(f"[INFO] Event retries : {args.event_retries}")
    print(f"[INFO] Capture retries: {args.capture_retries}")
    print("[INFO] Press Ctrl+C to stop.")

    if args.dry_run:
        print("[DRY-RUN] Listener would poll /capture_event and upload on event increment.")
        return 0

    ok_count = 0
    fail_count = 0
    handled_events = 0
    rng = random.Random(args.split_seed)
    split_training = 0
    split_testing = 0
    run_id = dt.datetime.now(dt.UTC).strftime("%Y%m%dT%H%M%SZ")

    ok, current = fetch_capture_event_count_with_retries(
        camera_base_url,
        args.request_timeout_sec,
        args.event_retries,
        args.retry_backoff_ms,
    )
    if not ok:
        print(f"[ERROR] Could not read {event_url}")
        print(f"        -> {current}")
        print("        Flash updated ESP firmware with /capture_event endpoint first.")
        return 1
    assert isinstance(current, int)
    last_count = current
    print(f"[INFO] Initial capture_events={last_count}")

    try:
        while True:
            ok, current = fetch_capture_event_count_with_retries(
                camera_base_url,
                args.request_timeout_sec,
                args.event_retries,
                args.retry_backoff_ms,
            )
            if not ok:
                fail_count += 1
                print(f"[WARN] Event poll failed: {current}")
                time.sleep(args.poll_ms / 1000.0)
                continue
            assert isinstance(current, int)
            if current > last_count:
                delta = current - last_count
                print(f"[INFO] Detected {delta} new button event(s).")
                for _ in range(delta):
                    target_category = select_category(args.category, rng, args.test_ratio)
                    if target_category == "training":
                        split_training += 1
                    else:
                        split_testing += 1

                    cap_ok, cap_payload = fetch_camera_jpeg_with_retries(
                        camera_base_url,
                        args.request_timeout_sec,
                        args.capture_retries,
                        args.retry_backoff_ms,
                        source_tag="listener",
                    )
                    if not cap_ok:
                        fail_count += 1
                        print(f"[UPLOAD] Capture failed -> {cap_payload}")
                        continue
                    assert isinstance(cap_payload, (bytes, bytearray))

                    handled_events += 1
                    file_name = f"{args.camera_id}_{run_id}_btn_{handled_events:05d}.jpg"
                    metadata_json = merge_metadata(
                        args.metadata_json,
                        {
                            "camera_id": args.camera_id,
                            "capture_source": "esp_webapp_button",
                            "capture_url": capture_url,
                            "event_index": handled_events,
                        },
                    )
                    up_ok, up_payload = upload_bytes(
                        file_name=file_name,
                        payload=bytes(cap_payload),
                        api_key=args.api_key,
                        category=target_category,
                        label=args.label,
                        metadata_json=metadata_json,
                        disallow_duplicates=args.disallow_duplicates,
                        add_date_id=args.add_date_id,
                        timeout_sec=args.request_timeout_sec,
                    )
                    if up_ok:
                        ok_count += 1
                        print(f"[UPLOAD] {file_name} -> {target_category} OK")
                    else:
                        fail_count += 1
                        print(f"[UPLOAD] {file_name} -> {target_category} FAILED")
                        print(f"         -> {up_payload}")

                    if args.max_events and handled_events >= args.max_events:
                        print("[INFO] Reached --max-events limit, stopping listener.")
                        print("\n[SUMMARY]")
                        print(f"  Events handled: {handled_events}")
                        print(f"  Success      : {ok_count}")
                        print(f"  Failed       : {fail_count}")
                        if args.category == "auto":
                            print(f"  Split        : training={split_training}, testing={split_testing}")
                        return 0 if fail_count == 0 else 3

                last_count = current

            time.sleep(args.poll_ms / 1000.0)
    except KeyboardInterrupt:
        print("\n[INFO] Listener stopped by user.")
        print("[SUMMARY]")
        print(f"  Events handled: {handled_events}")
        print(f"  Success      : {ok_count}")
        print(f"  Failed       : {fail_count}")
        if args.category == "auto":
            print(f"  Split        : training={split_training}, testing={split_testing}")
        return 0 if fail_count == 0 else 3


def main() -> int:
    load_dotenv_envvars(Path.cwd())
    args = parse_args()
    args.api_key = resolve_api_key(args.api_key)
    if not args.api_key:
        print("[ERROR] Missing API key. Provide --api-key or set EI_API_KEY in env/.env")
        return 2

    try:
        validate_metadata_json(args.metadata_json)
    except ValueError as e:
        print(f"[ERROR] {e}")
        return 2

    if args.mode == "files":
        return run_files_mode(args)
    if args.mode == "camera":
        return run_camera_mode(args)
    if args.mode == "listen-button":
        return run_listener_mode(args)
    print(f"[ERROR] Unsupported mode: {args.mode}")
    return 2


if __name__ == "__main__":
    sys.exit(main())

