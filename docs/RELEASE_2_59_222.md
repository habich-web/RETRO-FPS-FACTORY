# v2.59.222 — Build failure evidence repair

The previous v2.59.221 Windows option-9 run exited with code 22 during compilation, but the diagnostic ZIP omitted compiler output. This release redirects all native compiler output to `reports/native_build_output.txt`, packages that file automatically even when the build fails, and prints the final 35 lines of errors on failure. No Windows compilation success is claimed. Existing v2.59.221 architectural work is preserved. The exact root cause of the prior code-22 failure is not established from the incomplete upload.
