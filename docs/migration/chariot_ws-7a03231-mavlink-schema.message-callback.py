# Keep the subject line without its result counts, and the Co-Authored-By trailers. The bodies describe
# parts of the source commits that are not in this repository; they stay in the archive.
import re
lines = message.split(b"\n")
subject = re.sub(rb" \(\d+/\d+\)", b"", lines[0])
trailers = [l for l in lines[1:] if l.startswith(b"Co-Authored-By:")]
return subject + b"\n" + (b"\n" + b"\n".join(trailers) + b"\n" if trailers else b"")
