.PHONY: list install start clean

list:
	@echo "=== All targets ==="
	@echo "list:     show this help"
	@echo "install:  npm install dependencies"
	@echo "start:    start the server"
	@echo "clean:    remove node_modules and uploads"

install:
	cd server && npm install

start:
	mkdir -p server/public/uploads
	cd server && npm run start

clean:
	rm -rf server/node_modules server/public/uploads
