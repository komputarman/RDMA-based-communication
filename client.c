/ general utility
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

//posix and system libraries
#include <errno.h>
#include <unistd.h>

// networking libraries
#include<sys/socket.h>
#include<netinet/in.h>
#include <arpa/inet.h>

//rdma library
#include<infiniband/verbs.h>

//project macros
#define SERVER_PORT 7471
#define BUFFER_SIZE 1024

//structure to hold RDMA resources
struct rdma_resources{
     struct ibv_context *ctx; //device context
     struct ibv_pd *pd;       //protection domain
     struct ibv_mr *send_mr;  //memory region for sending
     struct ibv_mr *recv_mr;  //memory region for receiving
     struct ibv_cq *cq;       //completion queue
     struct ibv_qp *qp;       //queue pair
     char *send_buffer;       //local memory for outgoing data
     char *recv_buffer;       //local memory for incoming data
};
struct routing_metadata{
     unint32_t qp_num;  //queue pair number
     uint16_t lid;       //local identifier
};

//in case of failure during kernel bypass
void die(const char *reason){
     perror(reason);
     exit(EXIT_FAILURE);
}

int setup_tcp_client(const char *server_ip){
     int sock = socket(AF_INET, SOCK_STREAM, 0);
     if(sock == -1){
          die("socket creation failed");
          
     }

     struct sockaddr_in server_addr = {
          .sin_family = AF_INET,
          .sin_port = htons(SERVER_PORT)
     }

     //convert ipv4 from text to binary
     if(inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0){
          die("Invalid address / Address not supported");
     }

     printf("Attempting to connect to server at &s: %d....\n",server_ip, SERVER_PORT);
     
     if(connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) <0){
          die("Connection to server failed");
     }

     printf("Successfully connected to server!\n");
     return sock;
}
int post_recv(struct rdma_resources *res){
     //define scatter gather element
     struct ibv_sge sge = {
          .addr = (uintptr_t)res->recv_buffer,
          .length = BUFFER_SIZE,
          .lkey = res->recv_mr->lkey
     };

     //define the receive work request
     struct ibv_recv_wr recv_wr  = {
          .wr =2,
          .sg_list = &sge,
          .num_sge =1,
          .next = NULL
     }
     struct ibv_recv_wr *bad_wr;

     //push teh request to the receive queue
     return ibv_post_recv(res0>qp, &recv_wr, &bad_wr);
}

//to post work request
int post_send(struct rdma_resources *res){
     //define sge
     struct ibv_sge sge ={
          .addr = (uintptr_t)res->send_buffer,
          .length = BUFFER_SIZE,
          .lkey = res->send_mr->lkey
     };
     //define send work request
     struct ibv_send_wr send_wr ={
          .wr_id =1,
          .sg_list = &sge,
          .num_sge =1,
          .opcode = IBV_WR_SEND,
          .send_flags= IBV_SEND_SIGNALED
     };
     struct ibv_send_wr *bad_wr;

     //push teh request to teh send queue
     return ibv_post_send(res->qp, &send_wr, &bad_wr);
}

//helper function to poll for completion
void poll_completion(struct rdma_resources *res){
     struct ibv_wc wc;
     int num_comp;

     printf("Polling for completion...\n");
     do{
          num_comp = ibv_poll_cq(res->cq, 1, &wc);
     }while(num_comp == 0);

     if(num_comp < 0){
          die("Failed to poll completion queue");
     }
     // Verify that the operation was actually successful
     if(wc.status != IBV_WC_SUCCCESS){
          fprintf(stderr, "Work completion failed with status: %s\n",ibv_wc_status_str(wc.status));
          exit(EXIT_FAILURE);
     }
     printf("Operation completed successfully! (WR ID: %llu)\n",wc.wr_id);
}
// Helper function to safely destroy RDMA resources
void cleanup_resources(struct rdma_resources *res) {
    // 1. Destroy the Queue Pair
    if (res->qp) ibv_destroy_qp(res->qp);
    
    // 2. Destroy the Completion Queue
    if (res->cq) ibv_destroy_cq(res->cq);
    
    // 3. Deregister Memory Regions
    if (res->send_mr) ibv_dereg_mr(res->send_mr);
    if (res->recv_mr) ibv_dereg_mr(res->recv_mr);
    
    // 4. Free Local Buffers
    if (res->send_buffer) free(res->send_buffer);
    if (res->recv_buffer) free(res->recv_buffer);
    
    // 5. Deallocate the Protection Domain
    if (res->pd) ibv_dealloc_pd(res->pd);
    
    // 6. Close the Hardware Context
    if (res->ctx) ibv_close_device(res->ctx);
    
    printf("RDMA resources cleaned up successfully.\n");
}
// Helper function to safely destroy RDMA resources
void cleanup_resources(struct rdma_resources *res) {
    // 1. Destroy the Queue Pair
    if (res->qp) ibv_destroy_qp(res->qp);
    
    // 2. Destroy the Completion Queue
    if (res->cq) ibv_destroy_cq(res->cq);
    
    // 3. Deregister Memory Regions
    if (res->send_mr) ibv_dereg_mr(res->send_mr);
    if (res->recv_mr) ibv_dereg_mr(res->recv_mr);
    
    // 4. Free Local Buffers
    if (res->send_buffer) free(res->send_buffer);
    if (res->recv_buffer) free(res->recv_buffer);
    
    // 5. Deallocate the Protection Domain
    if (res->pd) ibv_dealloc_pd(res->pd);
    
    // 6. Close the Hardware Context
    if (res->ctx) ibv_close_device(res->ctx);
    
    printf("RDMA resources cleaned up successfully.\n");
}

int main(int argc, char* argv[]){
     //edge case of not providing IP
     if(argc != 2){
          fprintf(stderr,"Usage: %s <server_ip>\n",argv[0]);
          exit(EXIT_FAILURE);
     }

     //declare our resources
     struct rdma_resources res;

     //establish TCP connection to the server
     int server_fd = setup_tcp_client(argv[1]);

       //rdma device initialization
     struct ibv_device **dev_list = ibv_get_device_list(NULL);
     if(!dev_list){
          die("Failed to get RDMA device list");
     }

     struct ibv_device *device = dev_list[0]; //select the first device available

     res.ctx = ibv_open_device(device);
     if(!res.ctx){
          die("Failed to open RDMA device");
     }

     ibv_free_device_list(dev_list);
     
     printf("Using RDMA device: %s\n",ibv_get_device_name(device));

     //allocate the protection domain
     res.pd = ibv_alloc_pd(res.ctx);
     if(!res.pd){
          die("Failed to allocate protection domain");
     }

     //allocate and initialize the standard local memory buffers
     res.send_buffer = malloc(BUFFER_SIZE);
     res.recv_buffer = malloc(BUFFER_SIZE);
     if(!res.send_buffer || !res.recv_buffer){
          die("Failed to allocate memory buffers");
     }
     
     memset(res.send_buffer,0,BUFFER_SIZE); //to fill contigous memory with 0s to clean it up
     memset(res.recv_buffer,0,BUFFER_SIZE);

     // register the memory regions (MRs)
     res.send_mr = ibv_reg_mr(res.pd, res.send_buffer, BUFFER_SIZE, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE);
     res.recv_mr = ibv_reg_mr(res.pd, res.recv_buffer, BUFFER_SIZE, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE);

     if(!res.send_mr || !res.recv_mr){
          die("Failed to register memory regions\n");
     }
     printf("Protection Domain allocated and Memory regions registered successfully");

     //create the completion queue
     res.cq = ibv_create_cq(res.ctx, 10 , NULL , NULL, 0);
     if(!res.cq){
          die("Failed to create completion queue");
     }

     //initialize queue pair attributes
     struct ibv_qp_init_attr qp_init_attr = {
          .send_cq = res.cq,
          .recv_cq = res.cq,
          .cap = {
               .max_send_wr = 1, //max outstanding send work requests
               .max_recv_wr = 1,
               .max_send_sge = 1, //scatter gather element
               .max_recv_sge = 1
          },
          .qp_type = IBV_QPT_RC //reliable connection
     };

     //Create the queue pair(QP)
     res.qp = ibv_create_qp(res.pd, &qp_init_attr);
     if(!res.qp){
          die("Failed to create Queue pair");
     }

     // Transition QP to INIT state
     struct ibv_qp_attr attr = {
          .qp_state = IBC_QPS_INIT,
          .port_num = 1,
          .pkey_index = 0,
          .qp_access_flags = IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE
     };
     if(ibv_modify_qp(res.qp, &attr, IBV_QP_STATE | IBV_QP_PORT | IBV_QP_ACCESS_FLAGS)){
          die("Failed to transition QP to INIT");
     }

     printf("Queue Pair created and transitioned to INIT state successfully.\n");

     // getting the LID
     struct ibv_port_attr port_attr;
     if(ibv_query_port(res.ctx, 1, &port_attr)){
          die("Failed to query port");
     }

     //prepare local metadata and convert to netowkr byte order
     struct routing_metadata local_meta;
     local_meta.qp_num = htonl(res.qp->qp_num);
     local_meta.lid = htons(port_attr.lid);

     struct routing_metadata remote_meta;

     //TCP exchange
     if(write(server_fd, &local_meta, sizeof(local_meta)) != sizeof(local_meta)){
          die("Failed to send metadata");
     }
     
     if(read(server_fd, &remote_meta, sizeof(remote_meta))!=sizeof(remote_meta)){
          die("Failed to receive metadata");
     }
     
     //convert received metadata back to Host Byte Order
     uint32_t remote_qp_num = ntohl(remote_meta.qp_num);
     uint16_t remote_lid = ntohs(remote_meta.lid);

     printf("Exchanged Routing Metadata successfully.\n");
     printf("Remote QP number: %d\n",remote_qp_num);
     printf("Remote LID: %d\n",remote_lid);

     //transition to ready to receive
     struct ibv_qp_attr rtr_attr = {
          .qp_state = IBV_QPS_RTR,
          .path_mtu = IBV_MTU_1024,
          .dest_qp_num = remote_qp_num,
          .rq_psn = 0,
          .max_dest_rd_atomic = 1,
          .min_rnr_timer = 12,
          .ah_attr = {
               .is_global = 0,
               .dlid = remote_lid,
               .sl = 0,.src_path_bits = 0,
               .port_num =1
          }
     };

     if(ibv_modify_qp(res.qp, &rtr_attr,
                    IBV_QP_STATE | IBV_QP_AV | IBV_QP_PATH_MTU |
                    IBV_QP_DEST_QPN | IBV_QP_RQ_PSN |
                    IBV_QP_MAX_DEST_RD_ATOMIC | IBV_QP_MIN_RNR_TIMER))
     {
          die("Failed to transition QP to RTR");
     }

     //transition to Ready to send
     struct ibv_qp_attr rts_attr = {
          .qp_state = IBV_QPS_RTS,
          .timeout = 14,
          .retry_cnt = 7,
          .rnr_retry = 7,
          .sq_psn = 0,
          .max_rd_atomic = 1
     };

     if (ibv_modify_qp(res.qp, &rts_attr, 
                      IBV_QP_STATE | IBV_QP_TIMEOUT | IBV_QP_RETRY_CNT | 
                      IBV_QP_RNR_RETRY | IBV_QP_SQ_PSN | IBV_QP_MAX_QP_RD_ATOMIC))
     {
        die("Failed to transition QP to RTS");
     }

     printf("Queue Pair successfully transitioned to RTR and RTS states.\n");
     printf("Direct Memory channel is not fully established");
    
     // TCP Sync: Wait for the server to confirm its receive request is posted
     char sync_byte;
     if (read(server_fd, &sync_byte, 1) != 1) {
          die("Failed to read TCP sync byte");
     }

     printf("Server is ready. Loading data into the pinned send buffer...\n");
     snprintf(res.send_buffer, BUFFER_SIZE, 
               "Hello from the Client! This payload bypassed the OS Kernel.");

     printf("Posting send request to the hardware...\n");
     if (post_send(&res)) {
          die("Failed to post send request");
     }

     // Block and poll until the network card confirms the send is complete
     poll_completion(&res);

     printf("\nPayload successfully injected into remote memory!\n\n");

     // Phase 10: Graceful Teardown
     cleanup_resources(&res);
    

     close(server_fd);
     return 0;

}