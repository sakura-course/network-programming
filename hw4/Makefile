.PHONY: list install start start-nodes clean

list:
	@echo "=== All targets ==="
	@echo "list:         show this help"
	@echo "install:      npm install dependencies"
	@echo "start:        start the server"
	@echo "start-nodes:  start 5 IoT simulation nodes"
	@echo "clean:        remove node_modules"

install:
	cd server && npm install

start:
	cd server && npm run start

start-nodes:
	cd server && npm run nodes

clean:
	rm -rf server/node_modules
