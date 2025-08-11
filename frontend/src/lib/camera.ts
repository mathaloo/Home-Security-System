export class Camera {
    id: string;
    name: string;
    ws: WebSocket | null;

    constructor(id: string, name: string) {
        this.id = id;
        this.name = name;
        this.ws = null;
    }
};