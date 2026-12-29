import {httpRouter} from 'convex/server';
import {accounts,createAuth} from './auth';
const http=httpRouter();
accounts.registerRoutes(http,createAuth,{cors:true});
export default http;
