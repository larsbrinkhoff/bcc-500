# BCC-500 Resources

## Primary Sources

### Bitsavers Archives

**BCC Documentation**
- http://bitsavers.org/pdf/bcc/
- Company documentation, manuals, technical papers

**University of Hawaii / ALOHA**
- http://bitsavers.org/pdf/univOfHawaii/Aloha_BCC-500/
- Operational documentation from Hawaii deployment
- Key files:
  - `R-1_BCC500_DesignFeatures_Rev_Mar74.pdf` - CPU design details
  - `B75-1_NAS2-6700_FinalReport_Jan75.pdf` - NASA final report
  - `logbooks/` - Hardware maintenance logs
  - `pictures/` - Photos of the system
  - `schematics/` - Hardware schematics

**Tape Images**
- http://bitsavers.org/bits/UniversityOfHawaii/BCC-500/
- `bcc500Proof.tap` - 1979 system tape with OS and software

### GitHub Repository
- https://github.com/larsbrinkhoff/bcc-500
- Extracted files from tape image
- Documentation from Butler Lampson
- Text conversion tools

### Butler Lampson's Papers
- http://bwlampson.site/06a-BCC500Notes/06a-BCC500Notes.pdf
  "Some Remarks on a Large New Time-Sharing System"
- http://bwlampson.site/06-DynamicProtect/06-DynamicProtect.pdf
  "Dynamic Protection Structures"

### Computer History Museum
- https://www.computerhistory.org/collections/catalog/102743214
  Photos of BCC-500 system
- https://www.computerhistory.org/collections/catalog/102704104
  Wiring diagrams
- https://www.computerhistory.org/collections/catalog/102704105
  Design drawings
- https://www.computerhistory.org/collections/catalog/102728905
  ROM board photos

### Computer History Wiki
- http://gunkies.org/wiki/BCC_500
- http://gunkies.org/wiki/Berkeley_Computer_Corporation

## Related System Documentation

### SDS 940 (predecessor)
- http://bitsavers.org/pdf/sds/9xx/940/
- Technical manuals for the SDS 940
- Useful for understanding 940-compatible mode

### SIMH SDS 940 Emulator
- https://simh.trailing-edge.com/sds940.html
- Working emulator for the related SDS 940
- Source code useful for understanding instruction set

## Community Resources

### Retro Computing Forum
- https://retrocomputingforum.com/t/the-bcc-500-timesharing-system/3995
- Active discussion thread about BCC-500 emulation
- Updates on SIMH-based emulator development

### Open SIMH Project
- https://github.com/open-simh/simh
- Framework for building emulators
- SDS 940 simulator as reference

## Historical Context

### Project Genie
- https://en.wikipedia.org/wiki/Project_Genie
- UC Berkeley project that preceded BCC

### ALOHA Network
- https://en.wikipedia.org/wiki/ALOHAnet
- Wireless network that used BCC-500 as hub
- Inspired Ethernet

### Key People
- **Butler Lampson** - BCC founder, later Xerox PARC, Turing Award
- **Chuck Thacker** - BCC, later Xerox PARC (Alto), Turing Award
- **Peter Deutsch** - BCC, 940 OS developer
- **Wayne Lichtenberger** - Project Genie, later Cisco
- **Mel Pirtle** - Project Genie director

## Software on the Tape

Based on extracted file listings, the tape contains:

### System Software
- Operating system kernel
- File system
- Memory manager
- Scheduler

### Languages
- SPL compiler (System Programming Language)
- QSPL (940 version)
- LISP interpreter
- BASIC interpreter
- SNOBOL
- CAL (JOSS-like)
- Various assemblers

### Utilities
- Text editor (QED derivative)
- File utilities
- Debug tools

### Development Tools
- Microcode assembler (source available!)
- Cross-assembler for Intel 8080
- Linker/loader

## TODO: Needed Information

- [ ] Complete opcode documentation for native instruction set
- [ ] Microcode format specification
- [ ] I/O device programming details
- [ ] Memory mapping specifics
- [ ] Interrupt handling
- [ ] System call (SYSPOP) complete list
