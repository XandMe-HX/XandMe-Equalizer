"""Prevent a cloud-only build from being mistaken for a physical Direct Mic release.

This checkpoint intentionally cannot accept a production release until a reviewed signed
package and physical evidence workflow are implemented. No claimed or fabricated inputs.
"""
import argparse
import json
from pathlib import Path

def report(dist: Path) -> dict:
    host = dist / "XandMe Equalizer.exe"
    setup = dist / "XandMe-Equalizer-Setup-x64.exe"
    return {
        "host_artifact_present": host.is_file(),
        "host_installer_present": setup.is_file(),
        "production_apo_package": "unavailable (only isolated lab DLL)",
        "production_apo_activation_helper": "upstream adapter source integrated; signed deployment and physical activation not verified",
        "physical_endpoint_acceptance": "not performed",
        "stable_eligible": False,
        "classification": "cloud candidate; local test or separately provisioned APO only",
    }

def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--dist", type=Path, default=Path("dist"))
    parser.add_argument("--require-stable", action="store_true")
    args = parser.parse_args()
    result = report(args.dist)
    args.dist.mkdir(exist_ok=True, parents=True)
    (args.dist / "release-readiness.json").write_text(json.dumps(result, indent=2)+"\n", encoding="utf-8")
    print(json.dumps(result, indent=2))
    return 1 if args.require_stable and not result["stable_eligible"] else 0

if __name__ == "__main__":
    raise SystemExit(main())
