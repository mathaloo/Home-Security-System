export class Camera {
    id: string;
    ws: WebSocket | null;

    constructor(id: string) {
        this.id = id;
        this.ws = null;
    }
};