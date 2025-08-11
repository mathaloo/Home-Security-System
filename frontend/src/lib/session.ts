import { Camera } from "./camera";

interface LoginResponse {
    Authorization: string;
};

interface CameraResponse {
    id: string;
    name: string;
};

interface AllCamerasResponse {
    cameras: Array<CameraResponse>;
};

export class Session {
    private static server: string = "http://localhost:8888";
    private static apiUrl = Session.server + "/api";
    private static authToken: string = ""; 
    private static cameras: Array<Camera> = [];

    static async login(username: string, password: string): Promise<void> {
        if (Session.server === null) {
            return Promise.resolve();
        }

        let response = await fetch(Session.apiUrl + "/account/login", {
            method: "POST",
            body: JSON.stringify({ 
                username: username,
                password: password
            }),
            headers: {
                "Content-Type": "application/json"
            }
        })

        if (!response.ok)
            return;

        const authData: LoginResponse = await response.json();

        Session.authToken = authData.Authorization;

        return this.fetchAllCameras();
    }

    static async register(username: string, password: string): Promise<void> {
        if (Session.server === null) {
            return Promise.resolve();
        }

        let response = await fetch(Session.apiUrl + "/account/register", {
            method: "POST",
            body: JSON.stringify({ 
                username: username,
                password: password
            }),
            headers: {
                "Content-Type": "application/json"
            }
        })

        if (!response.ok)
            return;

        const authData: LoginResponse = await response.json();

        Session.authToken = authData.Authorization;

        return this.fetchAllCameras();
    }

    static async fetchAllCameras(): Promise<void> {
        if (Session.server === null) {
            return Promise.resolve();
        }

        let response = await fetch(Session.apiUrl + "/camera/all", {
            method: "GET",
            headers: {
                "Authorization": Session.authToken
            }
        })

        if (!response.ok)
            return;

        const cameraData: AllCamerasResponse = await response.json();

        Session.cameras = [];

        cameraData.cameras.forEach((cameraInfo) => {
            Session.cameras.push(new Camera(cameraInfo.id, cameraInfo.name))
            console.log(cameraInfo)
        }) 
    }

    static getCameras(): Array<Camera> {
        return Session.cameras;
    }

    static isAuthenticated(): boolean {
        return Session.authToken.length !== 0;
    }

}